/* Test harness for 084_wide_literals.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "084_wide_literals.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_wide_literals(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

int main(void) {
	const size_t N = 8;
	const uint64_t expected[8] = {
		0x7fffffffffffffffull,	/* 18446744073709551615 / 2 */
		0x7fffffffffffffffull,	/* the same in octal */
		1u,			/* (f64)18446744073709551615 is positive */
		0xffffffffffffffffull,	/* -9223372036854775808 + 9223372036854775807 == -1 */
		0xffffffffffffffffull,
		0xfffffffffffffffeull,
		0x8000000000000001ull,
		0x8000000000000000ull,
	};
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

	uint64_t* output = (uint64_t*)malloc(N * sizeof(uint64_t));
	psycl_buffer_handle_t buf_output = NULL;

	if (!output) {
		goto cleanup;
	}

	status = psycl_buffer_create_u64(&buf_output, N);
	PSYCL_TEST_CHECK(status);

	for (size_t i = 0; i < N; i++) {
		output[i] = 0x5555u;
	}

	status = psycl_buffer_write_u64(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	status = psycl_wide_literals(queue, N, buf_output, N, NULL);
	PSYCL_TEST_CHECK(status);

	status = psycl_queue_wait(queue);
	PSYCL_TEST_CHECK(status);

	status = psycl_buffer_read_u64(buf_output, output, N);
	PSYCL_TEST_CHECK(status);

	correct = true;
	for (size_t i = 0; i < N; i++) {
		if (output[i] != expected[i]) {
			fprintf(stderr, "FAIL: output[%zu] = %llx, expected %llx\n",
				i, (unsigned long long)output[i], (unsigned long long)expected[i]);
			correct = false;
		}
	}

cleanup:
	if (buf_output) psycl_buffer_destroy_u64(buf_output);
	free(output);
	psycl_runtime_fini();

	return correct ? 0 : 1;
}
