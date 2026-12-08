extern void *malloc(__SIZE_TYPE__);
volatile unsigned audit_mutable = 7;
void *allocate(void) { audit_mutable++; return malloc(16); }
