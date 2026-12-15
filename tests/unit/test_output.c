#include "ft_traceroute.h"
#include "test.h"

int g_tests_run;
int g_tests_failed;

#define A "10.0.0.1"
#define B "10.0.0.2"

/* Runs print_hop() on three probes answered by the given addresses (NULL: no reply) with
 * RTTs of 1, 2 and 3 ms, and returns the line it printed. */
static const char *hop(const char *first, const char *second, const char *third) {
	static char line[256];
	const char *from[] = {first, second, third};
	t_probe probes[3];
	FILE *tmp = tmpfile();
	int saved = dup(STDOUT_FILENO);
	size_t len;

	memset(probes, 0, sizeof(probes));
	for (int i = 0; i < 3; i++) {
		probes[i].replied = from[i] != NULL;
		probes[i].icmp_type = ICMP_TIME_EXCEEDED;
		probes[i].rtt = i + 1;
		if (from[i])
			inet_pton(AF_INET, from[i], &probes[i].from.sin_addr);
	}
	if (!tmp || saved < 0)
		return "cannot capture stdout";
	fflush(stdout);
	dup2(fileno(tmp), STDOUT_FILENO);
	print_hop(1, probes, 3, NAMES_HIDDEN);
	dup2(saved, STDOUT_FILENO);
	close(saved);
	rewind(tmp);
	len = fread(line, 1, sizeof(line) - 1, tmp);
	line[len] = '\0';
	fclose(tmp);
	return line;
}

/* The expected lines are the layout of real traceroute -n. */
static void test_hop_spacing(void) {
	CHECK_STR(hop(A, A, A), " 1  10.0.0.1  1.000 ms  2.000 ms  3.000 ms\n");
	CHECK_STR(hop(NULL, NULL, NULL), " 1  * * *\n");
	CHECK_STR(hop(NULL, A, A), " 1  * 10.0.0.1  2.000 ms  3.000 ms\n");
	CHECK_STR(hop(A, NULL, A), " 1  10.0.0.1  1.000 ms *  3.000 ms\n");
	CHECK_STR(hop(A, A, NULL), " 1  10.0.0.1  1.000 ms  2.000 ms *\n");
	CHECK_STR(hop(A, B, A), " 1  10.0.0.1  1.000 ms 10.0.0.2  2.000 ms 10.0.0.1  3.000 ms\n");
	CHECK_STR(hop(A, NULL, B), " 1  10.0.0.1  1.000 ms * 10.0.0.2  3.000 ms\n");
}

int main(void) {
	RUN(test_hop_spacing);

	printf("\n%d checks, %d failed\n", g_tests_run, g_tests_failed);
	return g_tests_failed != 0;
}
