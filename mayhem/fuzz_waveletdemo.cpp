// WaveletDemo CLI (Example/WaveletDemo/wavelets.c) run in-process: its main() is compiled as
// wavelets_main (-Dmain=wavelets_main) and called with a path to a PGM file, exactly as the CLI is.
// The tool derives its output names from argv[1], so the temp file is a short relative name in the
// (writable) cwd; the files it writes are removed after each input.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern "C" int wavelets_main(int argc, char **argv);

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char path[] = "wd.XXXXXX";
	int fd = mkstemp(path);
	if (fd < 0) return 0;
	size_t off = 0;
	while (off < size) { ssize_t w = write(fd, data + off, size - off); if (w <= 0) break; off += w; }
	close(fd);

	char *argv[] = { (char *)"WaveletDemo", path, NULL };
	wavelets_main(2, argv);

	// outputs: <path minus last 4 chars> + -wavelet.pgm / -decoded.pgm / -diff.pgm (/ -xN-diff.pgm)
	char base[32];
	snprintf(base, sizeof(base), "%s", path);
	base[strlen(base) - 4] = 0;
	const char *suffix[] = { "-wavelet.pgm", "-decoded.pgm", "-diff.pgm", "-x10-diff.pgm" };
	for (const char *s : suffix) { char out[64]; snprintf(out, sizeof(out), "%s%s", base, s); unlink(out); }
	unlink(path);
	return 0;
}
