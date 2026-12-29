// Metadata harness: CFHD_*Metadata reading the tuple stream embedded in a CineForm sample.
// Input = sample bytes, followed by selector bytes (metadata track, tag to find).
#include <stdint.h>
#include <stdlib.h>

#include <fuzzer/FuzzedDataProvider.h>

#include "CFHDDecoder.h"
#include "CFHDMetadata.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	FuzzedDataProvider provider(data, size);
	uint8_t track_sel = provider.ConsumeIntegral<uint8_t>();
	uint32_t find_tag = provider.ConsumeIntegral<uint32_t>();
	size_t n = provider.remaining_bytes();
	uint8_t *sample = (uint8_t *)malloc(n ? n : 1);
	if (!sample) return 0;
	provider.ConsumeData(sample, n);

	static const CFHD_MetadataTrack tracks[] = {
		METADATATYPE_ORIGINAL, METADATATYPE_ORIGINAL_FILTERED, METADATATYPE_MODIFIED,
		METADATATYPE_MODIFIED_FILTERED, METADATATYPE_MODIFIED_RIGHT, METADATATYPE_MODIFIED_LEFT };
	CFHD_MetadataTrack track = tracks[track_sel % (sizeof(tracks) / sizeof(tracks[0]))];

	CFHD_MetadataRef meta = NULL;
	if (CFHD_OpenMetadata(&meta) == CFHD_ERROR_OKAY)
	{
		if (CFHD_InitSampleMetadata(meta, track, sample, n) == CFHD_ERROR_OKAY)
		{
			void *block = NULL;
			size_t blocksize = 0;
			CFHD_ReadMetadataFromSample(meta, &block, &blocksize);

			CFHD_MetadataTag tag;
			CFHD_MetadataType type;
			void *value;
			CFHD_MetadataSize msize;
			while (CFHD_ReadMetadata(meta, &tag, &type, &value, &msize) == CFHD_ERROR_OKAY) {}
			CFHD_FindMetadata(meta, find_tag, &type, &value, &msize);
		}
		CFHD_CloseMetadata(meta);
	}
	free(sample);
	return 0;
}
