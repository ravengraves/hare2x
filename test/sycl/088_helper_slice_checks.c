/* Test harness for 088_helper_slice_checks.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "088_helper_slice_checks.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_helper_slice_checks(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

/* input[0] selects the operation that fails; line and column are those of
 * the index or of the slice expression in 088_helper_slice_checks.pka
 * (a tab is one column). Case 0 fails nowhere. */
struct slice_case {
	uint32_t which;
	uint32_t line;
	uint32_t col;
	const char* what;
};

static const struct slice_case cases[] = {
	{0u, 0u, 0u, "no failure"},
	{1u, 15u, 14u, "element read two calls below the kernel (twice_first -> first -> elem)"},
	{2u, 29u, 7u, "element store in a function that returns a value (store)"},
	{3u, 34u, 7u, "compound element store (bump)"},
	{4u, 39u, 10u, "slicing past the end (sum_window)"},
	{5u, 39u, 10u, "slicing with start > end (sum_window)"},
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
		status = psycl_helper_slice_checks(queue, 1, buf_input, buf_output, 1, buf_error);
		PSYCL_TEST_CHECK(status);
		status = psycl_queue_wait(queue);
		PSYCL_TEST_CHECK(status);

		psycl_error_t err = psycl_error_buffer_fetch(buf_error);
		uint32_t line = err.loc >> 16;
		uint32_t col = err.loc & 0xffffu;
		if (cases[c].which == 0u) {
			status = psycl_buffer_read_u32(buf_output, output, LEN);
			PSYCL_TEST_CHECK(status);
			/* twice_first 20, store 7, sum_window 7 + 31, pick 4 */
			if (err.code != 0u || output[0] != 69u) {
				fprintf(stderr, "FAIL: %s: error code %u at %u:%u, output %u (expected 69)\n",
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
