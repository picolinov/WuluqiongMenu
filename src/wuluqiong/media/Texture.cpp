#include "Texture.hpp"
#include "core/renderer/Renderer.hpp"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <objbase.h>
#include <wincodec.h>

namespace YimMenu::Wuluqiong
{
	namespace
	{
		using Microsoft::WRL::ComPtr;

		constexpr int MaxAtlasSide = 16384; // limite de textura 2D do D3D12
		constexpr int MaxFrameSide = 1920;
		constexpr int MinFrameSide = 256; // abaixo disso preferimos pular quadros a reduzir mais
		constexpr int DefaultDelayMs = 100;
		constexpr uint64_t ReleaseDelayFrames = 4; // frames em voo antes de liberar recursos da GPU
		constexpr DWORD UploadTimeoutMs = 5000;

		struct Decoded
		{
			std::weak_ptr<AnimatedImage> Target;
			bool Ok = false;
			std::vector<uint8_t> Pixels; // RGBA, AtlasWidth * AtlasHeight * 4
			int AtlasWidth = 0;
			int AtlasHeight = 0;
			int FrameWidth = 0;
			int FrameHeight = 0;
			int Frames = 0;
			int Cols = 1;
			std::vector<int> DelaysMs;

			int SourceWidth = 0;
			int SourceHeight = 0;
			int SourceFrames = 0;
			bool ReducedForAtlas = false; // escala reduzida além do limite de 1920 px para caber no atlas
		};

		struct Job
		{
			std::weak_ptr<AnimatedImage> Target;
			std::filesystem::path Path;
			LoadOptions Options;
		};

		struct DeferredRelease
		{
			std::vector<ComPtr<IUnknown>> Objects;
			bool HasDescriptor = false;
			D3D12_CPU_DESCRIPTOR_HANDLE Cpu{};
			D3D12_GPU_DESCRIPTOR_HANDLE Gpu{};
			uint64_t ReleaseAtFrame = 0;
		};

		struct State
		{
			std::mutex Mutex;
			std::condition_variable Cv;
			std::deque<Job> Jobs;
			std::deque<Decoded> Done;
			std::thread Worker;
			bool Stop = false;

			std::vector<std::weak_ptr<AnimatedImage>> Images;
			std::vector<DeferredRelease> Deferred;
			uint64_t Frame = 0;
		};

		// Nunca destruído de propósito: imagens estáticas podem ser destruídas depois dele no descarregamento da DLL
		State& GetState()
		{
			static State* state = new State();
			return *state;
		}

		std::string PathToUtf8(const std::filesystem::path& path)
		{
			auto u8 = path.u8string();
			return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
		}

		// ---------------------------------------------------------------- decodificação (thread de trabalho)

		std::optional<UINT> ReadMetadataUInt(IWICMetadataQueryReader* reader, const wchar_t* name)
		{
			if (!reader)
				return std::nullopt;

			PROPVARIANT value;
			PropVariantInit(&value);
			if (FAILED(reader->GetMetadataByName(name, &value)))
				return std::nullopt;

			std::optional<UINT> out;
			switch (value.vt)
			{
			case VT_UI1: out = value.bVal; break;
			case VT_UI2: out = value.uiVal; break;
			case VT_UI4: out = value.ulVal; break;
			default: break;
			}
			PropVariantClear(&value);
			return out;
		}

		struct AtlasPlan
		{
			int FrameWidth = 0;
			int FrameHeight = 0;
			int Count = 0;
			int Cols = 1;
			int Rows = 1;
			bool ReducedForAtlas = false;
		};

		// Quadros no tamanho original (até 1920 px de lado); só reduz a escala ou pula quadros se não couber no atlas
		AtlasPlan PlanAtlas(int width, int height, int sourceFrames, int maxWidth)
		{
			AtlasPlan plan;
			plan.Count = sourceFrames;
			float scale = std::min(1.0f, static_cast<float>(MaxFrameSide) / static_cast<float>(std::max(width, height)));
			if (maxWidth > 0)
				scale = std::min(scale, static_cast<float>(maxWidth) / static_cast<float>(width));

			while (true)
			{
				plan.FrameWidth = std::max(1, static_cast<int>(static_cast<float>(width) * scale + 0.5f));
				plan.FrameHeight = std::max(1, static_cast<int>(static_cast<float>(height) * scale + 0.5f));
				plan.Cols = std::max(1, std::min(plan.Count, MaxAtlasSide / plan.FrameWidth));
				plan.Rows = (plan.Count + plan.Cols - 1) / plan.Cols;
				if (plan.Rows * plan.FrameHeight <= MaxAtlasSide)
					return plan;

				// Primeiro reduz a escala; quando os quadros ficariam pequenos demais, pula quadros
				if (static_cast<float>(std::max(plan.FrameWidth, plan.FrameHeight)) * 0.85f >= static_cast<float>(MinFrameSide))
				{
					scale *= 0.85f;
					plan.ReducedForAtlas = true;
				}
				else
					plan.Count = std::max(1, plan.Count - std::max(1, plan.Count / 10));
			}
		}

		// Copia (reduzindo se preciso) uma fonte WIC para uma célula do atlas
		bool CopyToCell(IWICImagingFactory* factory, IWICBitmapSource* source, const AtlasPlan& plan, int cell, std::vector<uint8_t>& atlas, int atlasWidth)
		{
			UINT srcWidth = 0, srcHeight = 0;
			if (FAILED(source->GetSize(&srcWidth, &srcHeight)))
				return false;

			ComPtr<IWICBitmapSource> scaled = source;
			if (static_cast<int>(srcWidth) != plan.FrameWidth || static_cast<int>(srcHeight) != plan.FrameHeight)
			{
				ComPtr<IWICBitmapScaler> scaler;
				if (FAILED(factory->CreateBitmapScaler(&scaler)) || FAILED(scaler->Initialize(source, static_cast<UINT>(plan.FrameWidth), static_cast<UINT>(plan.FrameHeight), WICBitmapInterpolationModeFant)))
					return false;
				scaled = scaler;
			}

			int col = cell % plan.Cols;
			int row = cell / plan.Cols;
			UINT stride = static_cast<UINT>(atlasWidth) * 4;
			size_t offset = (static_cast<size_t>(row) * plan.FrameHeight * atlasWidth + static_cast<size_t>(col) * plan.FrameWidth) * 4;
			UINT size = stride * static_cast<UINT>(plan.FrameHeight - 1) + static_cast<UINT>(plan.FrameWidth) * 4;
			return SUCCEEDED(scaled->CopyPixels(nullptr, stride, size, atlas.data() + offset));
		}

		ComPtr<IWICBitmapSource> ToRgba(IWICImagingFactory* factory, IWICBitmapSource* source)
		{
			ComPtr<IWICFormatConverter> converter;
			if (FAILED(factory->CreateFormatConverter(&converter)))
				return nullptr;
			if (FAILED(converter->Initialize(source, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeMedianCut)))
				return nullptr;
			return converter;
		}

		Decoded DecodeStatic(IWICImagingFactory* factory, IWICBitmapDecoder* decoder, const LoadOptions& options)
		{
			Decoded out;
			ComPtr<IWICBitmapFrameDecode> frame;
			if (FAILED(decoder->GetFrame(0, &frame)))
				return out;

			auto rgba = ToRgba(factory, frame.Get());
			UINT width = 0, height = 0;
			if (!rgba || FAILED(rgba->GetSize(&width, &height)) || width == 0 || height == 0)
				return out;

			auto plan = PlanAtlas(static_cast<int>(width), static_cast<int>(height), 1, options.MaxWidth);
			out.AtlasWidth = plan.FrameWidth;
			out.AtlasHeight = plan.FrameHeight;
			out.Pixels.resize(static_cast<size_t>(out.AtlasWidth) * out.AtlasHeight * 4);
			if (!CopyToCell(factory, rgba.Get(), plan, 0, out.Pixels, out.AtlasWidth))
				return out;

			out.FrameWidth = plan.FrameWidth;
			out.FrameHeight = plan.FrameHeight;
			out.Frames = 1;
			out.Cols = 1;
			out.DelaysMs = {DefaultDelayMs};
			out.SourceWidth = static_cast<int>(width);
			out.SourceHeight = static_cast<int>(height);
			out.SourceFrames = 1;
			out.Ok = true;
			return out;
		}

		Decoded DecodeGif(IWICImagingFactory* factory, IWICBitmapDecoder* decoder, UINT sourceFrames, const LoadOptions& options)
		{
			if (options.FirstFrameOnly)
				sourceFrames = 1;

			Decoded out;

			// Tamanho da "tela lógica" do GIF; sem ele, usa o primeiro quadro
			ComPtr<IWICMetadataQueryReader> globalReader;
			decoder->GetMetadataQueryReader(&globalReader);
			UINT canvasWidth = ReadMetadataUInt(globalReader.Get(), L"/logscrdesc/Width").value_or(0);
			UINT canvasHeight = ReadMetadataUInt(globalReader.Get(), L"/logscrdesc/Height").value_or(0);
			if (canvasWidth == 0 || canvasHeight == 0)
			{
				ComPtr<IWICBitmapFrameDecode> first;
				if (FAILED(decoder->GetFrame(0, &first)) || FAILED(first->GetSize(&canvasWidth, &canvasHeight)) || canvasWidth == 0 || canvasHeight == 0)
					return out;
			}

			auto plan = PlanAtlas(static_cast<int>(canvasWidth), static_cast<int>(canvasHeight), static_cast<int>(sourceFrames), options.MaxWidth);
			out.AtlasWidth = plan.Cols * plan.FrameWidth;
			out.AtlasHeight = plan.Rows * plan.FrameHeight;
			out.Pixels.resize(static_cast<size_t>(out.AtlasWidth) * out.AtlasHeight * 4);

			// Quadros escolhidos (espalhados) quando há mais quadros do que cabem
			std::vector<UINT> selected(plan.Count);
			for (int i = 0; i < plan.Count; ++i)
				selected[i] = static_cast<UINT>(static_cast<uint64_t>(i) * sourceFrames / plan.Count);

			const size_t canvasPixels = static_cast<size_t>(canvasWidth) * canvasHeight;
			std::vector<uint32_t> canvas(canvasPixels, 0);
			std::vector<uint32_t> saved;
			std::vector<uint32_t> framePixels;
			std::vector<int> delays(sourceFrames, DefaultDelayMs);

			UINT prevDisposal = 0;
			UINT prevLeft = 0, prevTop = 0, prevWidth = 0, prevHeight = 0;
			int nextCell = 0;

			for (UINT f = 0; f < sourceFrames && nextCell < plan.Count; ++f)
			{
				ComPtr<IWICBitmapFrameDecode> frame;
				if (FAILED(decoder->GetFrame(f, &frame)))
					return out;

				ComPtr<IWICMetadataQueryReader> reader;
				frame->GetMetadataQueryReader(&reader);
				UINT left = ReadMetadataUInt(reader.Get(), L"/imgdesc/Left").value_or(0);
				UINT top = ReadMetadataUInt(reader.Get(), L"/imgdesc/Top").value_or(0);
				UINT delay = ReadMetadataUInt(reader.Get(), L"/grctlext/Delay").value_or(0) * 10; // centésimos -> ms
				UINT disposal = ReadMetadataUInt(reader.Get(), L"/grctlext/Disposal").value_or(0);
				delays[f] = delay == 0 ? DefaultDelayMs : static_cast<int>(delay);

				// Descarte do quadro anterior
				if (prevDisposal == 2)
				{
					for (UINT y = prevTop; y < std::min(prevTop + prevHeight, canvasHeight); ++y)
						for (UINT x = prevLeft; x < std::min(prevLeft + prevWidth, canvasWidth); ++x)
							canvas[static_cast<size_t>(y) * canvasWidth + x] = 0;
				}
				else if (prevDisposal == 3 && saved.size() == canvasPixels)
				{
					canvas = saved;
				}

				if (disposal == 3)
					saved = canvas;

				// Quadro atual, sobre o anterior, na posição dele
				auto rgba = ToRgba(factory, frame.Get());
				UINT width = 0, height = 0;
				if (!rgba || FAILED(rgba->GetSize(&width, &height)))
					return out;

				framePixels.resize(static_cast<size_t>(width) * height);
				if (FAILED(rgba->CopyPixels(nullptr, width * 4, width * height * 4, reinterpret_cast<BYTE*>(framePixels.data()))))
					return out;

				for (UINT y = 0; y < height && top + y < canvasHeight; ++y)
				{
					for (UINT x = 0; x < width && left + x < canvasWidth; ++x)
					{
						uint32_t pixel = framePixels[static_cast<size_t>(y) * width + x];
						if ((pixel >> 24) != 0) // transparência do GIF é binária
							canvas[static_cast<size_t>(top + y) * canvasWidth + left + x] = pixel;
					}
				}

				if (f == selected[nextCell])
				{
					ComPtr<IWICBitmap> bitmap;
					if (FAILED(factory->CreateBitmapFromMemory(canvasWidth, canvasHeight, GUID_WICPixelFormat32bppRGBA, canvasWidth * 4, static_cast<UINT>(canvasPixels * 4), reinterpret_cast<BYTE*>(canvas.data()), &bitmap)))
						return out;
					if (!CopyToCell(factory, bitmap.Get(), plan, nextCell, out.Pixels, out.AtlasWidth))
						return out;
					++nextCell;
				}

				prevDisposal = disposal;
				prevLeft = left;
				prevTop = top;
				prevWidth = width;
				prevHeight = height;
			}

			if (nextCell != plan.Count)
				return out;

			// Cada quadro escolhido dura até o próximo escolhido: a duração total não muda
			out.DelaysMs.resize(plan.Count);
			for (int i = 0; i < plan.Count; ++i)
			{
				UINT end = i + 1 < plan.Count ? selected[i + 1] : sourceFrames;
				int sum = 0;
				for (UINT f = selected[i]; f < end; ++f)
					sum += delays[f];
				out.DelaysMs[i] = sum;
			}

			out.FrameWidth = plan.FrameWidth;
			out.FrameHeight = plan.FrameHeight;
			out.Frames = plan.Count;
			out.Cols = plan.Cols;
			out.SourceWidth = static_cast<int>(canvasWidth);
			out.SourceHeight = static_cast<int>(canvasHeight);
			out.SourceFrames = static_cast<int>(sourceFrames);
			out.ReducedForAtlas = plan.ReducedForAtlas;
			out.Ok = true;
			return out;
		}

		Decoded Decode(IWICImagingFactory* factory, const std::filesystem::path& path, const LoadOptions& options)
		{
			std::error_code ec;
			if (!std::filesystem::exists(path, ec))
			{
				LOG(WARNING) << "Imagem nao encontrada: " << PathToUtf8(path);
				return {};
			}

			ComPtr<IWICBitmapDecoder> decoder;
			UINT frames = 0;
			GUID container{};
			if (!factory || FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder)) || FAILED(decoder->GetFrameCount(&frames)) || frames == 0 || FAILED(decoder->GetContainerFormat(&container)))
			{
				LOG(WARNING) << "Imagem corrompida ou formato nao suportado: " << PathToUtf8(path);
				return {};
			}

			Decoded out = container == GUID_ContainerFormatGif ? DecodeGif(factory, decoder.Get(), frames, options) : DecodeStatic(factory, decoder.Get(), options);
			if (!out.Ok)
			{
				LOG(WARNING) << "Falha ao decodificar a imagem: " << PathToUtf8(path);
				return out;
			}

			if (out.ReducedForAtlas)
				LOGF(INFO, "{}: quadros reduzidos para {}x{} para caber no atlas de {} px.", PathToUtf8(path), out.FrameWidth, out.FrameHeight, MaxAtlasSide);
			if (out.Frames < out.SourceFrames)
				LOGF(INFO, "{}: {} de {} quadros usados para caber no atlas de {} px.", PathToUtf8(path), out.Frames, out.SourceFrames, MaxAtlasSide);
			return out;
		}

		void WorkerMain()
		{
			auto& s = GetState();
			bool comReady = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));

			ComPtr<IWICImagingFactory> factory;
			if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
				LOG(WARNING) << "Nao foi possivel criar o IWICImagingFactory.";

			while (true)
			{
				Job job;
				{
					std::unique_lock lock(s.Mutex);
					s.Cv.wait(lock, [&] {
						return s.Stop || !s.Jobs.empty();
					});
					if (s.Stop)
						break;
					job = std::move(s.Jobs.front());
					s.Jobs.pop_front();
				}

				if (job.Target.expired())
					continue;

				Decoded result;
				try
				{
					result = Decode(factory.Get(), job.Path, job.Options);
				}
				catch (const std::bad_alloc&)
				{
					// Atlas grande (até 16384x16384 = 1 GB) sem memória livre: a imagem fica como falha
					LOG(WARNING) << "Memoria insuficiente para carregar a imagem: " << PathToUtf8(job.Path);
					result = {};
				}
				result.Target = job.Target;

				std::lock_guard lock(s.Mutex);
				s.Done.push_back(std::move(result));
			}

			factory.Reset();
			if (comReady)
				CoUninitialize();
		}

		void EnsureWorkerLocked(State& s)
		{
			if (!s.Jobs.empty() && !s.Worker.joinable())
			{
				s.Stop = false;
				s.Worker = std::thread(WorkerMain);
			}
			s.Cv.notify_one();
		}

		void EnqueueLocked(State& s, Job job)
		{
			s.Jobs.push_back(std::move(job));
			EnsureWorkerLocked(s);
		}

		void StopWorker(State& s)
		{
			{
				std::lock_guard lock(s.Mutex);
				s.Stop = true;
			}
			s.Cv.notify_all();
			if (s.Worker.joinable())
				s.Worker.join();

			std::lock_guard lock(s.Mutex);
			s.Stop = false;
		}

		// ---------------------------------------------------------------- GPU (thread de renderização)

		void ReleaseNow(DeferredRelease& item)
		{
			if (item.HasDescriptor)
				Renderer::FreeSrvDescriptor(item.Cpu, item.Gpu);
			item.Objects.clear();
			item.HasDescriptor = false;
		}

		// Tira a textura e o descritor do objeto e devolve o pacote para liberar depois (vazio se não havia nada)
		std::optional<DeferredRelease> TakeForRelease(ComPtr<ID3D12Resource>& resource, D3D12_CPU_DESCRIPTOR_HANDLE& cpu, D3D12_GPU_DESCRIPTOR_HANDLE& gpu)
		{
			std::optional<DeferredRelease> item;
			if (resource || gpu.ptr != 0)
			{
				item.emplace();
				if (resource)
					item->Objects.push_back(resource);
				item->HasDescriptor = gpu.ptr != 0;
				item->Cpu = cpu;
				item->Gpu = gpu;
			}
			resource.Reset();
			cpu = {};
			gpu = {};
			return item;
		}

		struct GpuTexture
		{
			ComPtr<ID3D12Resource> Resource;
			D3D12_CPU_DESCRIPTOR_HANDLE Cpu{};
			D3D12_GPU_DESCRIPTOR_HANDLE Gpu{};
		};

		// Envia pixels RGBA para uma textura nova e cria o descritor SRV
		bool UploadRgba(const uint8_t* pixels, int pixelWidth, int pixelHeight, GpuTexture& out)
		{
			ID3D12Device* device = Renderer::GetDevice();
			ID3D12CommandQueue* queue = Renderer::GetCommandQueue();
			if (!device || !queue || !pixels || pixelWidth <= 0 || pixelHeight <= 0)
				return false;

			const UINT width = static_cast<UINT>(pixelWidth);
			const UINT height = static_cast<UINT>(pixelHeight);

			// Textura na memória da GPU
			D3D12_HEAP_PROPERTIES defaultHeap{};
			defaultHeap.Type = D3D12_HEAP_TYPE_DEFAULT;
			defaultHeap.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
			defaultHeap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;

			D3D12_RESOURCE_DESC texDesc{};
			texDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
			texDesc.Width = width;
			texDesc.Height = height;
			texDesc.DepthOrArraySize = 1;
			texDesc.MipLevels = 1;
			texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			texDesc.SampleDesc.Count = 1;
			texDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
			texDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

			ComPtr<ID3D12Resource> texture;
			if (FAILED(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &texDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&texture))))
				return false;

			// Upload buffer com linhas alinhadas a 256 bytes
			const UINT uploadPitch = (width * 4 + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1u) & ~(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1u);
			const UINT64 uploadSize = static_cast<UINT64>(height) * uploadPitch;

			D3D12_HEAP_PROPERTIES uploadHeap = defaultHeap;
			uploadHeap.Type = D3D12_HEAP_TYPE_UPLOAD;

			D3D12_RESOURCE_DESC bufDesc{};
			bufDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
			bufDesc.Width = uploadSize;
			bufDesc.Height = 1;
			bufDesc.DepthOrArraySize = 1;
			bufDesc.MipLevels = 1;
			bufDesc.Format = DXGI_FORMAT_UNKNOWN;
			bufDesc.SampleDesc.Count = 1;
			bufDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
			bufDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

			ComPtr<ID3D12Resource> upload;
			if (FAILED(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&upload))))
				return false;

			void* mapped = nullptr;
			D3D12_RANGE readRange{0, 0};
			if (FAILED(upload->Map(0, &readRange, &mapped)))
				return false;
			for (UINT y = 0; y < height; ++y)
				std::memcpy(static_cast<uint8_t*>(mapped) + static_cast<size_t>(y) * uploadPitch, pixels + static_cast<size_t>(y) * width * 4, static_cast<size_t>(width) * 4);
			D3D12_RANGE writtenRange{0, static_cast<SIZE_T>(uploadSize)};
			upload->Unmap(0, &writtenRange);

			// Cópia com command list própria
			D3D12_TEXTURE_COPY_LOCATION src{};
			src.pResource = upload.Get();
			src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
			src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			src.PlacedFootprint.Footprint.Width = width;
			src.PlacedFootprint.Footprint.Height = height;
			src.PlacedFootprint.Footprint.Depth = 1;
			src.PlacedFootprint.Footprint.RowPitch = uploadPitch;

			D3D12_TEXTURE_COPY_LOCATION dst{};
			dst.pResource = texture.Get();
			dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			dst.SubresourceIndex = 0;

			D3D12_RESOURCE_BARRIER barrier{};
			barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
			barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
			barrier.Transition.pResource = texture.Get();
			barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
			barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
			barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

			ComPtr<ID3D12Fence> fence;
			if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))))
				return false;

			HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
			if (!event)
				return false;

			ComPtr<ID3D12CommandAllocator> allocator;
			ComPtr<ID3D12GraphicsCommandList> list;
			if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))) || FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr, IID_PPV_ARGS(&list))))
			{
				CloseHandle(event);
				return false;
			}

			list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
			list->ResourceBarrier(1, &barrier);
			if (FAILED(list->Close()))
			{
				CloseHandle(event);
				return false;
			}

			ID3D12CommandList* lists[] = {list.Get()};
			queue->ExecuteCommandLists(1, lists);

			bool finished = SUCCEEDED(queue->Signal(fence.Get(), 1)) && SUCCEEDED(fence->SetEventOnCompletion(1, event)) && WaitForSingleObject(event, UploadTimeoutMs) == WAIT_OBJECT_0;
			CloseHandle(event);

			if (!finished)
			{
				// A GPU ainda pode estar copiando: segura tudo por mais alguns frames antes de soltar
				DeferredRelease item;
				item.Objects = {texture, upload, allocator, list, fence};
				item.ReleaseAtFrame = GetState().Frame + ReleaseDelayFrames * 30;
				std::lock_guard lock(GetState().Mutex);
				GetState().Deferred.push_back(std::move(item));
				return false;
			}

			// Descritor SRV
			D3D12_CPU_DESCRIPTOR_HANDLE cpu{};
			D3D12_GPU_DESCRIPTOR_HANDLE gpu{};
			if (!Renderer::AllocSrvDescriptor(&cpu, &gpu))
			{
				LOG(WARNING) << "Sem descritores SRV livres para a textura.";
				return false;
			}

			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			device->CreateShaderResourceView(texture.Get(), &srvDesc, cpu);

			out.Resource = texture;
			out.Cpu = cpu;
			out.Gpu = gpu;
			return true;
		}

		bool CreateTexture(const Decoded& data, AnimatedImage& image)
		{
			GpuTexture atlas;
			if (!UploadRgba(data.Pixels.data(), data.AtlasWidth, data.AtlasHeight, atlas))
				return false;

			image.Release();
			image.Resource = atlas.Resource;
			image.CpuHandle = atlas.Cpu;
			image.GpuHandle = atlas.Gpu;
			image.Id = static_cast<ImTextureID>(atlas.Gpu.ptr);
			image.SourceWidth = data.SourceWidth;
			image.SourceHeight = data.SourceHeight;
			image.AtlasWidth = data.AtlasWidth;
			image.AtlasHeight = data.AtlasHeight;
			image.Width = data.FrameWidth;
			image.Height = data.FrameHeight;
			image.Frames = data.Frames;
			image.Cols = data.Cols;
			image.DelaysMs = data.DelaysMs;
			image.Failed = false;
			image.Valid = true;

			double megabytes = static_cast<double>(data.AtlasWidth) * data.AtlasHeight * 4.0 / (1024.0 * 1024.0);
			LOGF(INFO, "Textura carregada: {} ({}x{}, {} quadro(s) de {}x{}, atlas {}x{}, ~{:.1f} MB)", PathToUtf8(image.Path), data.SourceWidth, data.SourceHeight, data.Frames, data.FrameWidth, data.FrameHeight, data.AtlasWidth, data.AtlasHeight, megabytes);
			return true;
		}
	}

	AnimatedImage::~AnimatedImage()
	{
		Release();
	}

	void AnimatedImage::GetUV(int frameIndex, ImVec2& uv0, ImVec2& uv1) const
	{
		if (!Valid || Frames <= 0 || AtlasWidth <= 0 || AtlasHeight <= 0)
		{
			uv0 = ImVec2(0.0f, 0.0f);
			uv1 = ImVec2(1.0f, 1.0f);
			return;
		}

		int frame = ((frameIndex % Frames) + Frames) % Frames;
		int col = frame % Cols;
		int row = frame / Cols;
		float w = static_cast<float>(AtlasWidth);
		float h = static_cast<float>(AtlasHeight);
		uv0 = ImVec2(static_cast<float>(col * Width) / w, static_cast<float>(row * Height) / h);
		uv1 = ImVec2(static_cast<float>((col + 1) * Width) / w, static_cast<float>((row + 1) * Height) / h);
	}

	void AnimatedImage::Release()
	{
		if (auto atlas = TakeForRelease(Resource, CpuHandle, GpuHandle))
		{
			auto& s = GetState();
			std::lock_guard lock(s.Mutex);
			atlas->ReleaseAtFrame = s.Frame + ReleaseDelayFrames;
			s.Deferred.push_back(std::move(*atlas));
		}

		Id = ImTextureID{};
		Valid = false;
	}

	namespace Textures
	{
		std::shared_ptr<AnimatedImage> Load(const std::filesystem::path& path, LoadOptions options)
		{
			auto image = std::make_shared<AnimatedImage>();
			image->Path = path;
			image->Options = options;

			auto& s = GetState();
			std::lock_guard lock(s.Mutex);
			s.Images.push_back(image);
			EnqueueLocked(s, {image, path, options});
			return image;
		}

		void ProcessUploads()
		{
			if (!Renderer::GetDevice() || !Renderer::GetCommandQueue())
				return;

			auto& s = GetState();
			std::optional<Decoded> ready;
			std::vector<DeferredRelease> toRelease;
			{
				std::lock_guard lock(s.Mutex);
				++s.Frame;

				// Recursos que a GPU já terminou de usar
				for (auto it = s.Deferred.begin(); it != s.Deferred.end();)
				{
					if (it->ReleaseAtFrame <= s.Frame)
					{
						toRelease.push_back(std::move(*it));
						it = s.Deferred.erase(it);
					}
					else
						++it;
				}

				// Imagens perdidas num ReleaseAll voltam para a fila; as destruídas saem da lista
				std::erase_if(s.Images, [](const std::weak_ptr<AnimatedImage>& weak) {
					return weak.expired();
				});
				for (auto& weak : s.Images)
				{
					if (auto image = weak.lock(); image && image->NeedsReload)
					{
						image->NeedsReload = false;
						EnqueueLocked(s, {image, image->Path, image->Options});
					}
				}
				// Trabalhos que ficaram na fila quando a thread parou num ReleaseAll
				EnsureWorkerLocked(s);

				// Uma textura por frame, para não pesar
				if (!s.Done.empty())
				{
					ready = std::move(s.Done.front());
					s.Done.pop_front();
				}
			}

			for (auto& item : toRelease)
				ReleaseNow(item);

			if (!ready)
				return;

			auto image = ready->Target.lock();
			if (!image)
				return;

			if (!ready->Ok || !CreateTexture(*ready, *image))
			{
				image->Valid = false;
				image->Failed = true;
			}
		}

		void ReleaseAll()
		{
			auto& s = GetState();
			StopWorker(s);

			std::vector<DeferredRelease> toRelease;
			{
				std::lock_guard lock(s.Mutex);
				toRelease = std::move(s.Deferred);
				s.Deferred.clear();

				for (auto& weak : s.Images)
				{
					auto image = weak.lock();
					if (!image)
						continue;

					auto atlas = TakeForRelease(image->Resource, image->CpuHandle, image->GpuHandle);
					if (atlas)
					{
						toRelease.push_back(std::move(*atlas));
						image->Id = ImTextureID{};
						image->NeedsReload = true;
					}
					image->Valid = false;
				}
			}

			// A GPU já está parada aqui (o Renderer espera a fence antes)
			for (auto& item : toRelease)
				ReleaseNow(item);
		}
	}
}
