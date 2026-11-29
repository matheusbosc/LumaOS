/**
 * @file hexdump.c
 * @brief Hexdump utility for displaying memory contents in hexadecimal.
 *
 * Based on the original implementation by ccbrown:
 * https://gist.github.com/ccbrown/9722406
 *
 * Modified by Matheus Boscariol.
 *
 * @author ccbrown (original implementation)
 * @author Matheus Boscariol (modifications)
 * @date 23/03/2014
 * @copyright See original source for licensing information.
 */

#include <kernel/hexdump.h>
#include <stddef.h>
#include <kernel/kprintf.h>


void hexdump(const void* data, const size_t size) {
	//TODO: Comment this function
	char ascii[17];

	ascii[16] = '\0';
	
	for (size_t i = 0; i < size; ++i) {
		kprintf("%02X ", ((unsigned char*)data)[i]);
	
		if (((unsigned char*)data)[i] >= ' ' && ((unsigned char*)data)[i] <= '~') 
			ascii[i % 16] = ((unsigned char*)data)[i];
		else 
			ascii[i % 16] = '.';
	
		if ((i+1) % 8 == 0 || i+1 == size) {
			kprintf(" ");
	
			if ((i+1) % 16 == 0) {
				kprintf("|  %s \n", ascii);
			} else if (i+1 == size) {
				ascii[(i+1) % 16] = '\0';
	
				if ((i+1) % 16 <= 8) 
					kprintf(" ");
	
				for (size_t j = (i + 1) % 16; j < 16; ++j)
					kprintf("   ");
	
				kprintf("|  %s \n", ascii);
			}
		}
	}
}

