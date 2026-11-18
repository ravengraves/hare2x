/* Test harness for 086_for_after_ops.pka - Pure C11 */
#include "pika_sycl_runtime.h"
#include "psycl_test.h"
#include "086_for_after_ops.hpp"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

extern int psycl_for_after_ops(psycl_queue_handle_t queue, size_t global_0,
				psycl_buffer_handle_t input, psycl_buffer_handle_t output,
				size_t N, psycl_buffer_handle_t error);

/* The same quantities, computed with while loops. */
static uint32_t expect(uint32_t u) {
	uint32_t bit_length = 0, doublings = 0, popcount = 0, fill_steps = 0;
	uint32_t last_toggle = 9, orbit = 0, halvings = 0;
	uint32_t x;

	x = u;
	while (x != 0) { bit_length++; x = x / 2; }

	x = 1;
	while (x < u) { doublings++; x = x * 2; }

	for (int b = 0; b < 32; b++) {
		if ((u >> b) & 1u) popcount++;
	}

	/* bits 0, 1, 2, ... of the low byte are tried in turn until all its set bits are in */
	x = 0;
	while (x != (u & 0xffu)) { x = x | ((u & 0xffu) & (1u << fill_steps)); fill_steps++; }

	if ((u & 7u) != 0) last_toggle = ((u & 7u) - 1) % 2;

	x = u % 7;
	while (x != 0) { orbit++; x = (x + 3) % 7; }

	x = u;
	while (x > 1) { halvings++; x = x / 2; }
	uint32_t parity = 0;
	for (int b = 0; b < 32; b++) {
		if ((halvings >> b) & 1u) parity ^= 1u;
	}

	return bit_length | (doublings << 6) | (popcount << 12) | (fill_steps << 18) |
		(last_toggle << 24) | (orbit << 28) | (parity << 31);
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

	status = psycl_for_after_ops(queue, N, buf_input, buf_output, N, NULL);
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
