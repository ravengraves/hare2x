/* Test harness for 089_array_forms.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "089_array_forms.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_array_forms(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

/* The sums the kernel takes over its arrays and slices. */
static uint32_t expect(uint32_t u) {
	return (4 * u + 6) + (3 * u + 6) + (u + 1) + (2 * u + 1) + (u + u % 4) + (1 + u % 3) + 6;
}

int main(void) {
	const size_t N = 512;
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

	uint32_t* input = (uint32_t*)malloc(N * sizeof(uint32_t));
	uint32_t* output = (uint32_t*)malloc(N * sizeof(uint32_t));
	psycl_buffer_handle_t buf_input = NULL;
	psycl_buffer_handle_t buf_output = NULL;

	if (!input || !output) {
		goto cleanup;
	}

	status = psycl_buffer_create_u32(&buf_input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_create_u32(&buf_output, N);
	PSYCL_TEST_CHECK(status);

	for (size_t i = 0; i < N; i++) {
		/* small values, then values spread over 24 bits */
		input[i] = i < 300 ? (uint32_t)i : (uint32_t)(i * 40503u + 17u) & 0xffffffu;
		output[i] = 0xffffffffu;
	}

	status = psycl_buffer_write_u32(buf_input, input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_write_u32(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	status = psycl_array_forms(queue, N, buf_input, buf_output, N, NULL);
	PSYCL_TEST_CHECK(status);

	status = psycl_queue_wait(queue);
	PSYCL_TEST_CHECK(status);

	status = psycl_buffer_read_u32(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	correct = true;
	for (size_t i = 0; i < N; i++) {
		uint32_t expected = expect(input[i]);
		if (output[i] != expected) {
			fprintf(stderr, "FAIL: output[%zu] = %x, expected %x (input %x)\n",
				i, (unsigned)output[i], (unsigned)expected, (unsigned)input[i]);
			correct = false;
			break;
		}
	}

cleanup:
	if (buf_input) psycl_buffer_destroy_u32(buf_input);
	if (buf_output) psycl_buffer_destroy_u32(buf_output);
	free(input);
	free(output);
	psycl_runtime_fini();

	return correct ? 0 : 1;
}
