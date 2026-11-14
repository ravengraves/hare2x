/* Test harness for 079_for_three_clause.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "079_for_three_clause.hpp"

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>

extern int psycl_for_three_clause(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

/* The value the kernel computes for element i, written independently in C. */
static float expected_value(size_t i) {
	int32_t n = (int32_t)(i % 8);
	int32_t triangle = n * (n + 1) / 2;
	int32_t first_square_above = 1;
	while (first_square_above * first_square_above <= n) {
		first_square_above++;
	}
	int32_t halvings = 0;
	for (int32_t m = n + 1; m > 1; m /= 2) {
		halvings++;
	}
	int32_t call_clauses = n > 1 ? n * (n - 1) / 2 : 0;
	int32_t distinct_pairs = 6;
	return 6.0f * (float)i + (float)(triangle + first_square_above * 100
		+ halvings * 10000 + call_clauses + distinct_pairs);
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

	float* input = (float*)malloc(N * sizeof(float));
	float* output = (float*)malloc(N * sizeof(float));
	psycl_buffer_handle_t buf_input = NULL;
	psycl_buffer_handle_t buf_output = NULL;

	if (!input || !output) {
		goto cleanup;
	}

	status = psycl_buffer_create_f32(&buf_input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_create_f32(&buf_output, N);
	PSYCL_TEST_CHECK(status);

	for (size_t i = 0; i < N; i++) {
		input[i] = (float)i;
		output[i] = -1.0f;
	}

	status = psycl_buffer_write_f32(buf_input, input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_write_f32(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	status = psycl_for_three_clause(queue, N, buf_input, buf_output, N, NULL);
	PSYCL_TEST_CHECK(status);

	status = psycl_queue_wait(queue);
	PSYCL_TEST_CHECK(status);

	status = psycl_buffer_read_f32(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	/* Every value is a small integer, so the comparison is exact. */
	correct = true;
	for (size_t i = 0; i < N; i++) {
		float expected = expected_value(i);
		if (output[i] != expected) {
			fprintf(stderr, "FAIL: output[%zu] = %f, expected %f\n",
				i, (double)output[i], (double)expected);
			correct = false;
			break;
		}
	}

cleanup:
	if (buf_input) psycl_buffer_destroy_f32(buf_input);
	if (buf_output) psycl_buffer_destroy_f32(buf_output);
	free(input);
	free(output);
	psycl_runtime_fini();

	return correct ? 0 : 1;
}
