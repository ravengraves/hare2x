/* Test harness for 082_compound_assign.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "082_compound_assign.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_compound_assign(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

/* The same operations as the kernel, written out with plain operators. */
static uint64_t mix(uint64_t x, uint64_t y) {
	uint64_t v = x;
	v = v | y;
	v = v & 0x0ffffffffffffff7ull;
	v = v ^ (y << 4);
	v = v << 3;
	v = v >> 1;
	v = v + 7;
	v = v - 2;
	v = v * 3;
	v = v / 2;
	v = v % 1000003ull;
	return v;
}

static int32_t halve(int32_t x) {
	/* x is negative here: an arithmetic shift, spelled without relying on >> */
	int32_t v = -((-x + 1) / 2);
	return v | 1;
}

static uint64_t expect(uint64_t x) {
	uint64_t a0 = x | 0xf0u;
	uint64_t a1 = 5ull << (x & 7u);
	a0 = a0 ^ a1;
	a1 = a1 & 0x3fu;
	a0 = a0 >> 2;
	uint64_t out = mix(x, a0);
	out = out ^ a1;
	out = out << 1;
	out = out | ((uint64_t)(halve(-9 - (int32_t)(x & 3u)) & 0xff) << 56);
	return out;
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

	uint64_t* input = (uint64_t*)malloc(N * sizeof(uint64_t));
	uint64_t* output = (uint64_t*)malloc(N * sizeof(uint64_t));
	psycl_buffer_handle_t buf_input = NULL;
	psycl_buffer_handle_t buf_output = NULL;

	if (!input || !output) {
		goto cleanup;
	}

	status = psycl_buffer_create_u64(&buf_input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_create_u64(&buf_output, N);
	PSYCL_TEST_CHECK(status);

	for (size_t i = 0; i < N; i++) {
		input[i] = (uint64_t)i * 0x9e3779b97f4a7c15ull + 3u;
		output[i] = 0u;
	}

	status = psycl_buffer_write_u64(buf_input, input, N);
	PSYCL_TEST_CHECK(status);
	status = psycl_buffer_write_u64(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	status = psycl_compound_assign(queue, N, buf_input, buf_output, N, NULL);
	PSYCL_TEST_CHECK(status);

	status = psycl_queue_wait(queue);
	PSYCL_TEST_CHECK(status);

	status = psycl_buffer_read_u64(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	correct = true;
	for (size_t i = 0; i < N; i++) {
		uint64_t expected = expect(input[i]);
		if (output[i] != expected) {
			fprintf(stderr, "FAIL: output[%zu] = %llx, expected %llx\n",
				i, (unsigned long long)output[i], (unsigned long long)expected);
			correct = false;
			break;
		}
	}

cleanup:
	if (buf_input) psycl_buffer_destroy_u64(buf_input);
	if (buf_output) psycl_buffer_destroy_u64(buf_output);
	free(input);
	free(output);
	psycl_runtime_fini();

	return correct ? 0 : 1;
}
