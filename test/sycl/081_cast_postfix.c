/* Test harness for 081_cast_postfix.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "081_cast_postfix.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_cast_postfix(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

int main(void) {
	const size_t N = 256;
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
		input[i] = (uint32_t)i;
		output[i] = 0xffffffffu;
	}

	status = psycl_buffer_write_u32(buf_input, input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_write_u32(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	status = psycl_cast_postfix(queue, N, buf_input, buf_output, N, NULL);
	PSYCL_TEST_CHECK(status);

	status = psycl_queue_wait(queue);
	PSYCL_TEST_CHECK(status);

	status = psycl_buffer_read_u32(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	correct = true;
	for (size_t i = 0; i < N; i++) {
		uint32_t expected = 6u * (uint32_t)i + 3u;
		if (output[i] != expected) {
			fprintf(stderr, "FAIL: output[%zu] = %u, expected %u\n",
				i, (unsigned)output[i], (unsigned)expected);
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
