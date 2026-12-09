#include <sbi/riscv_asm.h>
#include <sbi/riscv_encoding.h>
#include <sbi/sbi_types.h>
#include <sbi/crypdom_mkey.h>

#ifdef CRYPDOM

/* Encode lf.d rd, 0(rs1), 0: OPC_CUSTOM_0 (0x0b), funct3=0, imm12=0 */
#define crypdom_lf_d0(rd, rs1) \
	__asm__ __volatile__(".insn i 0x0b, 0, %0, %1, 0" \
			     : "=r"(rd) \
			     : "r"(rs1) \
			     : "memory")

static unsigned long crypdom_read_entropy(void)
{
	static volatile unsigned long spin = 0;
	unsigned long mix = 0x9e3779b97f4a7c15UL;
	for (int i = 0; i < 16; i++) {
		spin += (unsigned long)i + 1;
		mix ^= csr_read(CSR_CYCLE) + (mix << 6) + (mix >> 2);
	}
	return mix;
}

/* Stored in OpenSBI M-mode PMP-protected RW RAM so secondary harts load same MKEY */
static unsigned long crypdom_boot_mkey_lo;
static unsigned long crypdom_boot_mkey_hi;

void crypdom_mkey_init(bool cold_boot)
{
	unsigned long __attribute__((aligned(8))) buf[2];
	unsigned long *ptr = buf;
	unsigned long init_lo, init_hi, ent_lo, ent_hi, key_lo, key_hi;

	if (!cold_boot) {
		csr_write(CSR_MKEYL, crypdom_boot_mkey_lo);
		csr_write(CSR_MKEYH, crypdom_boot_mkey_hi);
		return;
	}

	init_lo = crypdom_read_entropy();
	init_hi = crypdom_read_entropy();
	csr_write(CSR_MKEYL, init_lo);
	csr_write(CSR_MKEYH, init_hi);

	/* Diffuse entropy through QARMAv2-64 via M-mode lf.d */
	ent_lo = crypdom_read_entropy();
	__asm__ __volatile__("sd %0, 0(%1)" : : "r"(ent_lo), "r"(ptr) : "memory");
	crypdom_lf_d0(key_lo, ptr);
	csr_write(CSR_MKEYL, key_lo);

	ent_hi = crypdom_read_entropy();
	__asm__ __volatile__("sd %0, 0(%1)" : : "r"(ent_hi), "r"(ptr) : "memory");
	crypdom_lf_d0(key_hi, ptr);
	csr_write(CSR_MKEYH, key_hi);

	crypdom_boot_mkey_lo = key_lo;
	crypdom_boot_mkey_hi = key_hi;

	buf[0] = 0;
	buf[1] = 0;
}

#endif /* CRYPDOM */
