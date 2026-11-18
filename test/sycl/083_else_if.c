/* Test harness for 083_else_if.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "083_else_if.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_else_if(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

/* One value per branch, selected with switch statements. */
static int64_t expect(uint32_t u) {
	int64_t pick = 2;
	int64_t band = 100;
	int64_t grade = 3000;
	int64_t r = 40000;

	if (u > 5) pick = 1;
	if (u == 3) pick = -1;

	switch (u) {
	case 0: case 1: band = 200; break;
	case 2: case 3: band = 300; break;
	case 4: case 5: band = 500; break;
	case 6: case 7: band = 700; break;
	default: break;
	}

	switch (u) {
	case 0: case 1: case 2: grade = 1000; break;
	case 3: case 4: case 5: grade = 2000; break;
	default: break;
	}

	switch (u) {
	case 0: r = 10000; break;
	case 1: r = 20000; break;
	case 2: r = 30000; break;
	default: break;
	}
	return pick + band + grade + r;
}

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
	int64_t* output = (int64_t*)malloc(N * sizeof(int64_t));
	psycl_buffer_handle_t buf_input = NULL;
	psycl_buffer_handle_t buf_output = NULL;

	if (!input || !output) {
		goto cleanup;
	}

	status = psycl_buffer_create_u32(&buf_input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_create_i64(&buf_output, N);
	PSYCL_TEST_CHECK(status);

	for (size_t i = 0; i < N; i++) {
		input[i] = (uint32_t)(i % 10);
		output[i] = -1;
	}

	status = psycl_buffer_write_u32(buf_input, input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_write_i64(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	status = psycl_else_if(queue, N, buf_input, buf_output, N, NULL);
	PSYCL_TEST_CHECK(status);

	status = psycl_queue_wait(queue);
	PSYCL_TEST_CHECK(status);

	status = psycl_buffer_read_i64(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	correct = true;
	for (size_t i = 0; i < N; i++) {
		int64_t expected = expect(input[i]);
		if (output[i] != expected) {
			fprintf(stderr, "FAIL: output[%zu] = %lld, expected %lld\n",
				i, (long long)output[i], (long long)expected);
			correct = false;
			break;
		}
	}

cleanup:
	if (buf_input) psycl_buffer_destroy_u32(buf_input);
	if (buf_output) psycl_buffer_destroy_i64(buf_output);
	free(input);
	free(output);
	psycl_runtime_fini();

	return correct ? 0 : 1;
}
