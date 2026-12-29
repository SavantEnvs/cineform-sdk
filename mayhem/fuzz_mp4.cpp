// MOV/MP4 atom parser used by the example tools (Example/mp4reader.cpp): takes a file path,
// so the input goes to a temp file first.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mp4reader.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	const char *tmp = getenv("TMPDIR");
	char path[512];
	snprintf(path, sizeof(path), "%s/fuzz_mp4.XXXXXX", tmp ? tmp : "/tmp");
	int fd = mkstemp(path);
	if (fd < 0) return 0;
	size_t off = 0;
	while (off < size) { ssize_t w = write(fd, data + off, size - off); if (w <= 0) break; off += w; }
	close(fd);

	void *src = OpenMP4Source(path, MOV_TRAK_TYPE, MOV_TRAK_SUBTYPE);
	if (src)
	{
		uint32_t n = GetNumberPayloads(src);
		uint32_t *payload = NULL;
		for (uint32_t i = 0; i < n && i < 64; i++)
		{
			float in, out;
			GetPayloadSize(src, i);
			GetPayloadTime(src, i, &in, &out);
			payload = GetPayload(src, payload, i);
		}
		FreePayload(payload);
		GetDuration(src);
		CloseSource(src);
	}
	unlink(path);
	return 0;
}
