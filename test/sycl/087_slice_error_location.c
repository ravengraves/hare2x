/* Test harness for 087_slice_error_location.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "087_slice_error_location.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_slice_error_location(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

/* input[0] selects the operation that fails; line and column are those of
 * the index or of the slice expression in 087_slice_error_location.pka
 * (a tab is one column). Case 0 fails nowhere. */
struct slice_case {
	uint32_t which;
	uint32_t line;
	uint32_t col;
	const char* what;
};

static const struct slice_case cases[] = {
	{0u, 0u, 0u, "no failure"},
	{1u, 33u, 13u, "element read s[rd]"},
	{2u, 34u, 5u, "element store s[wr]"},
	{3u, 35u, 20u, "slice of an array a[1..hi_a]"},
	{4u, 36u, 20u, "slice of a slice s[0..hi_s]"},
	{5u, 37u, 21u, "slice of a buffer input[0..hi_b]"},
};

int main(void) {
	const size_t LEN = 4;
	const size_t ncases = sizeof(cases) / sizeof(cases[0]);
	bool correct = false;
	int status = PSYCL_SUCCESS;

	status = psycl_runtime_init();
	if (status != PSYCL_SUCCESS) {
		return 1;
	}

	psycl_queue_handle_t queue = psycl_get_default_queue();
	if (!queue) {
		psycl_runtime_fini();
		return 1;
	}

	uint32_t input[4] = {0u, 7u, 0u, 0u};
	uint32_t output[4] = {0u, 0u, 0u, 0u};
	psycl_buffer_handle_t buf_input = NULL;
	psycl_buffer_handle_t buf_output = NULL;
	psycl_buffer_handle_t buf_error = NULL;

	status = psycl_buffer_create_u32(&buf_input, LEN);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_create_u32(&buf_output, LEN);
	PSYCL_TEST_CHECK(status);
	status = psycl_error_buffer_create(&buf_error);
	PSYCL_TEST_CHECK(status);

	correct = true;
	for (size_t c = 0; c < ncases; c++) {
		input[0] = cases[c].which;
		output[0] = 0xffffffffu;
		status = psycl_buffer_write_u32(buf_input, input, LEN);
		PSYCL_TEST_CHECK(status);
		status = psycl_buffer_write_u32(buf_output, output, LEN);
		PSYCL_TEST_CHECK(status);
		status = psycl_error_buffer_reset(buf_error);
		PSYCL_TEST_CHECK(status);

		/* One work item: the first failure in program order is the one recorded */
		status = psycl_slice_error_location(queue, 1, buf_input, buf_output, 1, buf_error);
		PSYCL_TEST_CHECK(status);
		status = psycl_queue_wait(queue);
		PSYCL_TEST_CHECK(status);

		psycl_error_t err = psycl_error_buffer_fetch(buf_error);
		uint32_t line = err.loc >> 16;
		uint32_t col = err.loc & 0xffffu;
		if (cases[c].which == 0u) {
			status = psycl_buffer_read_u32(buf_output, output, LEN);
			PSYCL_TEST_CHECK(status);
			/* v = 20, a[1] = 20, s[3] = 40, input[1] = 7 */
			if (err.code != 0u || output[0] != 87u) {
				fprintf(stderr, "FAIL: %s: error code %u at %u:%u, output %u (expected 87)\n",
					cases[c].what, (unsigned)err.code, (unsigned)line, (unsigned)col,
					(unsigned)output[0]);
				correct = false;
			}
		} else if (err.code != 1u || line != cases[c].line || col != cases[c].col) {
			fprintf(stderr, "FAIL: %s: error code %u at %u:%u, expected code 1 at %u:%u\n",
				cases[c].what, (unsigned)err.code, (unsigned)line, (unsigned)col,
				(unsigned)cases[c].line, (unsigned)cases[c].col);
			correct = false;
		}
	}

cleanup:
	if (status != PSYCL_SUCCESS) correct = false;
	if (buf_input) psycl_buffer_destroy_u32(buf_input);
	if (buf_output) psycl_buffer_destroy_u32(buf_output);
	if (buf_error) psycl_error_buffer_destroy(buf_error);
	psycl_runtime_fini();

	return correct ? 0 : 1;
}
