#include <sbi/riscv_asm.h>
#include <sbi/riscv_encoding.h>
#include <sbi/sbi_types.h>

#ifdef SIGRISCV

void mkey_init(void)
{
	static volatile int dummy_data = 0;
	int cnt;
	unsigned long __attribute__((aligned(8))) key_buffer[2];
	unsigned long *key_addr = key_buffer;
	unsigned long entropy_low, entropy_high;
	unsigned long encrypted_low, encrypted_high;
	unsigned long initial_mkey_low, initial_mkey_high;

	#define cycle_read_entropy() ({cnt = 10; while(cnt--){ dummy_data++; }; csr_read(CSR_CYCLE);})

	initial_mkey_low = cycle_read_entropy();
	csr_write(CSR_MKEYL, initial_mkey_low);

	initial_mkey_high = cycle_read_entropy();
	csr_write(CSR_MKEYH, initial_mkey_high);

	entropy_low = cycle_read_entropy();

	__asm__ __volatile__("sd %0, 0(%1)" : : "r"(entropy_low), "r"(key_addr) : "memory");

	ls(encrypted_low, 0, key_addr);
	csr_write(CSR_MKEYL, encrypted_low);

	entropy_high = cycle_read_entropy();

	__asm__ __volatile__("sd %0, 0(%1)" : : "r"(entropy_high), "r"(key_addr) : "memory");

	ls(encrypted_high, 0, key_addr);
	csr_write(CSR_MKEYH, encrypted_high);
	key_buffer[0] = 0;
	key_buffer[1] = 0;
}

#endif /* SIGRISCV */

