volatile unsigned audit_mutable __attribute__((section(".data.auditmutable"))) = 7;
unsigned read_mutable(void) { return audit_mutable++; }
