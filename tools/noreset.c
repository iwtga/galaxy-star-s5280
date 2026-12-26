/* LD_PRELOAD shim for Heimdall: the GT-S5280 bootloader stops answering after a USB reset.
 * Do standard CDC serial setup when the interface is claimed, and skip the reset.
 * Sends no flash commands of its own. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
typedef struct libusb_device_handle H;
extern int libusb_control_transfer(H *, uint8_t, uint8_t, uint16_t, uint16_t, unsigned char *, uint16_t, unsigned int);
extern int libusb_clear_halt(H *, unsigned char);
int libusb_claim_interface(H *h, int n)
{
	int (*real)(H *, int) = (int (*)(H *, int))dlsym(RTLD_NEXT, "libusb_claim_interface");
	unsigned char lc[7] = { 0x00, 0xC2, 0x01, 0x00, 0, 0, 8 }; /* 115200 8N1 */
	int r0 = n ? real(h, 0) : 0, r = real(h, n);
	if (r) return r;
	int a = libusb_control_transfer(h, 0x21, 0x20, 0, 0, lc, 7, 1000);
	int b = libusb_control_transfer(h, 0x21, 0x22, 3, 0, NULL, 0, 1000);
	int c = libusb_clear_halt(h, 0x02), d = libusb_clear_halt(h, 0x81);
	fprintf(stderr, "[shim] claimed %d (%d), setup %d %d %d %d\n", n, r0, a, b, c, d);
	return r;
}
int libusb_reset_device(H *h) { (void)h; fprintf(stderr, "[shim] reset skipped\n"); return 0; }
