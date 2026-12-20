/*
 * A cix release can be rebuilt by anyone who can read this catalogue:
 * its source is the public archive of the release's own tag.
 *
 * This repository is public. cix 0.3.0-5 and 0.3.0-6 named a commit on a
 * private forge and were published with no tag, so nobody outside that
 * site could fetch what they were built from. Both were built and are
 * immutable (cix ADR-0107), so they are the two exceptions below. The
 * list never grows: a release that fails here is fixed before it lands.
 *
 * It also holds the changelog to cixd's limit. 0.3.0-6 first landed with
 * 586 characters, and every sync refused it over 511.
 *
 * Releases before 0.3.0 are not read: the 0.2.57 line is history.
 */

#include <dirent.h>
#include <stdio.h>
#include <string.h>

#define PKG_DIR "recipes/package"
#define PREFIX "cix@"
#define SUFFIX ".cbs"
#define CHANGELOG_MAX 511

static const char *const g_built_from_a_private_url[] = { "0.3.0-5", "0.3.0-6" };

static int g_fail;

static void check_recipe(const char *file, const char *version)
{
	char path[512], want[256], line[8192];
	int private_ok = 0, saw_source = 0;
	size_t i;
	FILE *f;

	for (i = 0; i < sizeof(g_built_from_a_private_url) / sizeof(g_built_from_a_private_url[0]); i++)
		if (strcmp(version, g_built_from_a_private_url[i]) == 0)
			private_ok = 1;
	snprintf(path, sizeof(path), "%s/%s", PKG_DIR, file);
	snprintf(want, sizeof(want),
	         "url \"https://github.com/The-Cix-Project/cix/archive/%s.tar.gz\"", version);
	f = fopen(path, "r");
	if (f == NULL) {
		printf("FAIL: cannot read %s\n", path);
		g_fail = 1;
		return;
	}
	while (fgets(line, sizeof(line), f) != NULL) {
		const char *p = line + strspn(line, " \t");

		if (strncmp(p, want, strlen(want)) == 0)
			saw_source = 1;
		if (strncmp(p, "\"changelog\" \"", 13) == 0) {
			const char *end = strrchr(p + 13, '"');

			if (end == NULL || end - (p + 13) > CHANGELOG_MAX) {
				printf("FAIL: %s: the changelog is over %d characters, and cixd refuses it\n",
				       file, CHANGELOG_MAX);
				g_fail = 1;
			}
		}
	}
	fclose(f);
	if (!saw_source && !private_ok) {
		printf("FAIL: %s: its source must be the public archive of its own tag:\n"
		       "      %s\n"
		       "      push the tag %s to cix first\n",
		       file, want, version);
		g_fail = 1;
	}
}

int main(void)
{
	DIR *d = opendir(PKG_DIR);
	struct dirent *de;
	int checked = 0;

	if (d == NULL) {
		printf("FAIL: cannot open %s -- run from the repository root\n", PKG_DIR);
		return 1;
	}
	while ((de = readdir(d)) != NULL) {
		char version[128];
		size_t n = strlen(de->d_name);

		if (strncmp(de->d_name, PREFIX, strlen(PREFIX)) != 0 ||
		    n <= strlen(PREFIX) + strlen(SUFFIX) ||
		    strcmp(de->d_name + n - strlen(SUFFIX), SUFFIX) != 0)
			continue;
		n -= strlen(PREFIX) + strlen(SUFFIX);
		if (n >= sizeof(version))
			continue;
		memcpy(version, de->d_name + strlen(PREFIX), n);
		version[n] = '\0';
		if (strncmp(version, "0.2.", 4) == 0 || version[0] == 'v')
			continue;
		check_recipe(de->d_name, version);
		checked++;
	}
	closedir(d);
	if (checked == 0) {
		printf("FAIL: no cix release recipe was found to check\n");
		return 1;
	}
	printf("%d cix release recipes checked\n", checked);
	return g_fail;
}
