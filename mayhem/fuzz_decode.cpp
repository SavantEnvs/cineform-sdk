// Decoder harness: the CFHD_* sample-decode API as a caller (Example/TestCFHD.cpp) drives it.
// Input = one CineForm sample, followed by a selector byte (pixel format index / resolution),
// taken from the END of the input by FuzzedDataProvider so the sample bytes stay untouched.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <fuzzer/FuzzedDataProvider.h>

#include "CFHDDecoder.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	FuzzedDataProvider provider(data, size);
	uint8_t sel = provider.ConsumeIntegral<uint8_t>();
	size_t n = provider.remaining_bytes();
	// Exact-size heap copy, as TestCFHD reads a sample from a file: ASan sees any over-read.
	uint8_t *sample = (uint8_t *)malloc(n ? n : 1);
	if (!sample) return 0;
	provider.ConsumeData(sample, n);

	CFHD_DecoderRef dec = NULL;
	void *out = NULL;
	if (CFHD_OpenDecoder(&dec, NULL) == CFHD_ERROR_OKAY)
	{
		// (CFHD_ParseSampleHeader is exercised by fuzz_sampleheader)
		//CFHD_SampleHeader header;
		//CFHD_ParseSampleHeader(sample, n, &header);

		int32_t channels = 0;
		CFHD_GetSampleInfo(dec, sample, n, CFHD_SAMPLE_INFO_CHANNELS, &channels, sizeof(channels));

		CFHD_PixelFormat formats[64];
		int count = 0;
		if (CFHD_GetOutputFormats(dec, sample, n, formats, 64, &count) == CFHD_ERROR_OKAY && count > 0)
		{
			CFHD_PixelFormat fmt = formats[(sel >> 1) % count];
			CFHD_DecodedResolution res = (sel & 1) ? CFHD_DECODED_RESOLUTION_HALF : CFHD_DECODED_RESOLUTION_FULL;
			int w = 0, h = 0;
			CFHD_PixelFormat actual = CFHD_PIXEL_FORMAT_UNKNOWN;
			// Width/height 0: the decoder takes the sample's own dimensions, as TestCFHD does.
			if (CFHD_PrepareToDecode(dec, 0, 0, fmt, res, CFHD_DECODING_FLAGS_NONE,
					sample, n, &w, &h, &actual) == CFHD_ERROR_OKAY)
			{
				int32_t pitch = 0;
				uint32_t imgsize = 0;
				CFHD_VideoSelect vs = channels >= 2 ? VIDEO_SELECT_BOTH_EYES : VIDEO_SELECT_DEFAULT;
				if (CFHD_GetImagePitch(w, actual, &pitch) == CFHD_ERROR_OKAY &&
					CFHD_GetImageSize(w, h, actual, vs, STEREO3D_TYPE_DEFAULT, &imgsize) == CFHD_ERROR_OKAY &&
					imgsize > 0)
				{
					out = malloc(imgsize);
					if (out) CFHD_DecodeSample(dec, sample, n, out, pitch);
				}
			}
		}
		CFHD_CloseDecoder(dec);
	}
	free(out);
	free(sample);
	return 0;
}
