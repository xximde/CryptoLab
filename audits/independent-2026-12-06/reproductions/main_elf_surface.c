extern void *malloc(__SIZE_TYPE__);
__attribute__((visibility("default"))) void *crypto_get_alg(void) { return malloc(16); }
__attribute__((visibility("default"))) unsigned crypto_get_algorithms(void) { return 62; }
