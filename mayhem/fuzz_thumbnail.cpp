// Thumbnail harness: CFHD_GetThumbnail, a separate decode path over the sample bitstream.
#include <stdint.h>
#include <stdlib.h>

#include "CFHDDecoder.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	uint8_t *sample = (uint8_t *)malloc(size ? size : 1);
	if (!sample) return 0;
	for (size_t i = 0; i < size; i++) sample[i] = data[i];

	CFHD_DecoderRef dec = NULL;
	if (CFHD_OpenDecoder(&dec, NULL) == CFHD_ERROR_OKAY)
	{
		const size_t bufsize = 1 << 20;
		void *out = malloc(bufsize);
		if (out)
		{
			size_t w = 0, h = 0, sz = 0;
			// TestCFHD passes the pixel format (DPX0) in the flags argument.
			CFHD_GetThumbnail(dec, sample, size, out, bufsize, CFHD_PIXEL_FORMAT_DPX0, &w, &h, &sz);
			free(out);
		}
		CFHD_CloseDecoder(dec);
	}
	free(sample);
	return 0;
}
