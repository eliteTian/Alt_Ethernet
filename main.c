#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include "hwlib.h"
#include "socal.h"
//#include "socal/hps.h"
#include "hps.h"
#include "alt_ethernet.h"
#include "alt_rstmgr.h"
#include "alt_sysmgr.h"

#define HW_REGS_BASE ( ALT_STM_OFST )
#define HW_REGS_SPAN ( 0x04000000 )
#define HW_REGS_MASK ( HW_REGS_SPAN - 1 )

#define ONCHIP_RAM_BASE   0xFFFF0000
#define ONCHIP_RAM_SPAN ( 0x00010000 )
#define ONCHIP_RAM_MASK ( ONCHIP_RAM_SPAN - 1 )


#define USER_IO_DIR     (0x01000000)
#define BIT_LED         (0x01000000)
#define BUTTON_MASK     (0x02000000)

//static    alt_eth_emac_instance_t emac0, emac1;
//static    alt_eth_emac_instance_t emac1;

int main(int argc, char **argv) {

	void *virtual_base;
	int fd;
	uint32_t  gmac_version;
	uint32_t  stat;
    uint32_t  i;

	// map the address space for the LED registers into user space so we can interact with them.
	// we'll actually map in the entire CSR span of the HPS since we want to access various registers within that span
	if( ( fd = open( "/dev/mem", ( O_RDWR | O_SYNC ) ) ) == -1 ) {
		printf( "ERROR: could not open \"/dev/mem\"...\n" );
		return( 1 );
	}
    printf( "SUCCESS: \"/dev/mem\" successfully opened\n" );
	virtual_base = mmap( NULL, HW_REGS_SPAN, ( PROT_READ | PROT_WRITE ), MAP_SHARED, fd, HW_REGS_BASE );
	
	if( virtual_base == MAP_FAILED ) {
		printf( "ERROR: mmap() failed...\n" );
		close( fd );
		return( 1 );
	}

    int dma_fd = open("/dev/mem", O_RDWR | O_SYNC);
    void* dma_virtual_base = mmap(NULL, ONCHIP_RAM_SPAN, PROT_READ|PROT_WRITE, MAP_SHARED, dma_fd, ONCHIP_RAM_BASE);
	if( dma_virtual_base == MAP_FAILED ) {
		printf( "ERROR:dma mmap() failed...\n" );
		close( fd );
		return( 1 );
    }

    //pointer and a cast. treates this region of space as if it's the type
    alt_eth_emac_instance_t *emac1 = (alt_eth_emac_instance_t *)dma_virtual_base;

    printf( "SUCCESS: virtual_address and dma_virtual_address are 0x%08x and 0x%08x \n",( uint32_t )virtual_base, ( uint32_t )dma_virtual_base);

    
	// initialize the pio controller
	// led: set the direction of the HPS GPIO1 bits attached to LEDs to output
	//alt_setbits_word( ( virtual_base + ( ( uint32_t )( ALT_GPIO1_SWPORTA_DDR_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) ), USER_IO_DIR );
    gmac_version = alt_read_word ( virtual_base + ( ( uint32_t )( ALT_EMAC1_GMAC_VER_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
	printf( "SUCCESS: gmac eth1 version is %d\n",gmac_version );
    gmac_version = alt_read_word ( virtual_base + ( ( uint32_t )( ALT_EMAC0_GMAC_VER_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
	printf( "SUCCESS: gmac eth0 version is %d\n",gmac_version );

    stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_EMAC1_GMAC_SGMII_RGMII_SMII_CTL_STAT_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    printf( "SUCCESS: gmac eth1 link state is 0x %x\n",stat );
    //stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_EMAC0_GMAC_SGMII_RGMII_SMII_CTL_STAT_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    //printf( "SUCCESS: gmac eth0 link state is 0x %x\n",stat );

    stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_SYSMGR_EMAC_CTL_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    printf( "SUCCESS: system manager emac group's ctrl register is 0x %x\n",stat );

    stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_SYSMGR_EMAC_L3MST_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    printf( "SUCCESS: system manager emac group's L3MST register is 0x %x\n",stat );

    //stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_RSTMGR_PERMODRST_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    //printf( "SUCCESS: reset manager PERMODRST is 0x %x\n",stat );

    //alt_setbits_word( ( uint32_t )(ALT_RSTMGR_PERMODRST_ADDR) & ( uint32_t )( HW_REGS_MASK ), 0x00000001);
    
    //alt_setbits_word ( virtual_base + ( ( uint32_t )( ALT_RSTMGR_PERMODRST_ADDR ) & ( uint32_t )( HW_REGS_MASK ) , 0x00000001 ) );

    //stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_RSTMGR_PERMODRST_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    //printf( "SUCCESS: reset manager after user reset 's PERMODRST is 0x %x\n",stat );

    //Segnment error happened here;
    //alt_eth_emac_instance_t* p0 = &emac0;
    //alt_eth_emac_instance_t* p1 = &emac1;
    //dumb_t* p0 = &d0;
    //dumb_t* p1 = &d1;
    //alt_eth_dma_desc_t* desp0 = &des0;
    //alt_eth_dma_desc_t* desp1 = &des1;
   // alt_eth_emac_instance_t* emacp0 = &emac0;
   // alt_eth_emac_instance_t* emacp1 = &emac1;
    
    //printf( "pointers created and address assigned respectively, %x, %x\n",(uint32_t)(emacp1),(uint32_t)(emacp1) );
    //printf( "let's head on\n" );

    uint8_t test_frame[64] = {
        //ASUSTekCOMPU_:
        0x24,0x4b,0xfe,0xe0,0xef,0x05,
        //Altera_:
        0x00,0x07,0xed,0x42,0x9a,0x48,
        // EtherType = 0x0800 (IPv4)
        0x08,0x00,
        // Payload: 46 bytes filler
        'T','e','s','t',' ','f','r','a','m','e',' ','f','r','o','m',' ',
        'D','E','-','N','a','n','o',' ','E','M','A','C','!',' ','1','2',
        '3','4','5','6','7','8','9','0','!','!','!','!','!','!','!','!'
    };

    //emacp0->instance = 0;
    emac1->instance = 1;
    //alt_eth_dma_mac_config(virtual_base , emacp0);
    alt_eth_dma_mac_config(virtual_base,dma_virtual_base, emac1);
    //send packet
    printf( "Hufei: get ready to send packet\n" );
    alt_eth_send_packet(virtual_base, dma_virtual_base, test_frame, 64, 1, 1, emac1);
    printf( "Hufei: packet sent, check on wireshark\n" );

    uint32_t *p = (uint32_t *)emac1;
    uint32_t n = sizeof(*emac1) / sizeof(uint32_t);


    for (i = 0; i < n; i++) {
        fprintf(stderr, "After packet sent supposedly: DBG[%zu]: 0x%08x\n", i, p[i]);
        fflush(stderr);
    }

    //alt_eth_dma_mac_config

	// clean up our memory mapping and exit
	if( munmap( virtual_base, HW_REGS_SPAN ) != 0 ) {
		printf( "ERROR: munmap() failed...\n" );
		close( fd );
		return( 1 );
	}	
	if( munmap( dma_virtual_base, ONCHIP_RAM_SPAN ) != 0 ) {
		printf( "ERROR: dma munmap() failed...\n" );
		close( fd );
		return( 1 );
	}	
    
	close( fd );
	return( 0 );
}
