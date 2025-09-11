/******************************************************************************
 *
 * Copyright 2017 Altera Corporation. All Rights Reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software without
 * specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ******************************************************************************/
 
#include <stdio.h>
#include <string.h>
#include "altx_ethernet.h"
#include "alt_ethernet.h"
#include "alt_cache.h"

#include "alt_rstmgr.h"
#include "alt_sysmgr.h"
#include "alt_clkmgr.h"

#include "socal.h"
#include "hps.h"
//#include "alt_interrupt.h"
#include "alt_printf.h"
#define HW_REGS_BASE ( ALT_STM_OFST )
#define HW_REGS_SPAN ( 0x04000000 )
#define HW_REGS_MASK ( HW_REGS_SPAN - 1 )
#define ONCHIP_RAM_BASE   0xFFFF0000
#define ONCHIP_RAM_SPAN ( 0x00010000 )
#define ONCHIP_RAM_MASK ( ONCHIP_RAM_SPAN - 1 )

#ifdef ALT_DEBUG_ETHERNET
    #define dprintf printf
#else
    #define dprintf null_printf
#endif
 
/* Lookup tables for the emac registers 
   Cooresponding to Emac0, Emac1, and Emac 2 */
const void * Alt_Emac_Addr[] = {
    ALT_EMAC0_ADDR,
    ALT_EMAC1_ADDR
};

const void * Alt_Emac_Dma_Grp_Addr[] = {
    ALT_EMAC0_DMAGRP_ADDR,
    ALT_EMAC1_DMAGRP_ADDR
};



//
//static const void * Alt_Sysmgr_Emac_Addr[] = {
//    ALTX_SYSMGR_CORE_EMAC0_ADDR,
//    ALTX_SYSMGR_CORE_EMAC1_ADDR
//};

static const uint32_t Alt_Rstmgr_Permodrst_Emac_Set_Msk[] = {
    ALT_RSTMGR_PERMODRST_EMAC0_SET_MSK,
    ALT_RSTMGR_PERMODRST_EMAC1_SET_MSK
};

static const uint32_t Alt_Sysmgr_Fpgaintf_Module_Emac_Set_Msk[] = {
//    ALTX_SYSMGR_CORE_FPGAINTF_EN_3_EMAC_0_SET_MSK,
//    ALTX_SYSMGR_CORE_FPGAINTF_EN_3_EMAC_1_SET_MSK
    ALT_SYSMGR_FPGAINTF_MODULE_EMAC_0_SET_MSK,
    ALT_SYSMGR_FPGAINTF_MODULE_EMAC_1_SET_MSK
};

//static const uint32_t Alt_Sysmgr_Core_Emac_Phy_Intf_Sel_Set_Msk[] = {
//    ALTX_SYSMGR_CORE_EMAC0_PHY_INTF_SEL_SET_MSK,
//    ALTX_SYSMGR_CORE_EMAC1_PHY_INTF_SEL_SET_MSK
//};
//Hufei:
static const uint32_t Alt_Sysmgr_Emac_CTl_Phy_Intf_Sel_Set_Msk[] = {
    ALT_SYSMGR_EMAC_CTL_PHYSEL_0_SET_MSK,
    ALT_SYSMGR_EMAC_CTL_PHYSEL_1_SET_MSK 
};

/* Delay function used during ethernet setup */
void alt_eth_delay(volatile uint32_t delay)
{
    volatile uint32_t i; 
    
    for(i = delay; i != 0; i--);
}

/*  Reset the EMAC, Disable the FPGA Interface, and set the PHY mode  */
//Hufei: This modified function can correctly toggle emac reset.Verified.
void alt_eth_reset_mac(void* virtual_base, uint32_t instance)
{
    uint32_t stat;
    if (instance > 2) { return; }
    /* Reset the EMAC */
    fprintf( stderr, "Hufei: ready to reset the emac\n" );
    fflush(stderr);
    //Hufei: directly use original macro
    //alt_setbits_wordv( (virtual_base +  (( uint32_t ) (ALT_RSTMGR_PERMODRST_ADDR)& ( uint32_t )( HW_REGS_MASK )) ), Alt_Rstmgr_Permodrst_Emac_Set_Msk[instance]);
    //Hufei: Use new macro
    alt_setbits_wordv(virtual_base,( uint32_t ) ALT_RSTMGR_PERMODRST_ADDR & ( uint32_t )( HW_REGS_MASK ), Alt_Rstmgr_Permodrst_Emac_Set_Msk[instance]);
    fprintf( stderr, "Hufei: emac set properly\n" );
    fflush(stderr);

    /* Program the phy_intf_sel field of the emac* register in the System Manager to select
       RGMII PHY interface. */
    //Hufei: To do: mod this based upon cv soc
    //alt_replbits_word(virtual_base, Alt_Sysmgr_Emac_Addr[instance],
    //                  Alt_Sysmgr_Core_Emac_Phy_Intf_Sel_Set_Msk[instance],  
    //                  ALTX_SYSMGR_CORE_EMAC0_PHY_INTF_SEL_E_RGMII);
    //Hufei: Done: 
    //alt_replbits_word((virtual_base + ( ( uint32_t ) (ALT_SYSMGR_EMAC_CTL_ADDR)& ( uint32_t )( HW_REGS_MASK ))),
    //                  Alt_Sysmgr_Emac_CTl_Phy_Intf_Sel_Set_Msk[instance],  
    //                  ALT_SYSMGR_EMAC_CTL_PHYSEL_1_E_RGMII);

    //Hufei: Use new macro

    stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_SYSMGR_EMAC_CTL_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    fprintf( stderr, "BEFORE SETTING: system manager emac group's ctrl register is 0x %08x\n",stat );
    fflush(stderr);

    //alt_replbits_wordv(virtual_base,
    //                  ( uint32_t )ALT_SYSMGR_EMAC_CTL_ADDR & ( uint32_t )( HW_REGS_MASK ),
    //                  Alt_Sysmgr_Emac_CTl_Phy_Intf_Sel_Set_Msk[instance],  
    //                  ALT_SYSMGR_EMAC_CTL_PHYSEL_1_E_RGMII); 
    //
    alt_write_wordv  (virtual_base, ( uint32_t )ALT_SYSMGR_EMAC_CTL_ADDR & ( uint32_t )( HW_REGS_MASK ), 0x00000006);              


    fprintf( stderr, "Hufei: emac reprogram phy mode done\n" );
    fflush(stderr);          
    stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_SYSMGR_EMAC_CTL_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    fprintf( stderr, "RIGHT AFTER SETTING: system manager emac group's ctrl register is 0x %08x\n",stat );
    fflush(stderr);


    /* Disable the Ethernet Controller FPGA interface by clearing the emac_* bit in the fpgaintf_en_3
      register of the System Manager. */
    //Hufei: TO DO
    //alt_clrbits_wordv(virtual_base, ALTX_SYSMGR_CORE_FPGAINTF_EN_3_ADDR, Alt_Sysmgr_Fpgaintf_En_3_Emac_Set_Msk[instance]);     
    //Hufei:Done
    //alt_clrbits_wordv( (virtual_base +  (( uint32_t ) (ALT_SYSMGR_FPGAINTF_MODULE_ADDR)& ( uint32_t )( HW_REGS_MASK ))),  Alt_Sysmgr_Fpgaintf_Module_Emac_Set_Msk[instance]);      
    //Hufei: use new macro
    alt_clrbits_wordv( virtual_base,  ( uint32_t )(ALT_SYSMGR_FPGAINTF_MODULE_ADDR)& ( uint32_t )( HW_REGS_MASK ),  Alt_Sysmgr_Fpgaintf_Module_Emac_Set_Msk[instance]);      
    fprintf( stderr, "Hufei: emac FPGA disable done\n" );
    fflush(stderr);  
    /* clear the emac* bit in the per0modrst register of
       the Reset Manager to bring the EMAC out of reset. */
    //Hufei: TO do
    //alt_clrbits_wordv(virtual_base, ALT_RSTMGR_PER0MODRST_ADDR, Alt_Rstmgr_Per0modrst_Emac_Set_Msk[instance]);
    //Hufei: Done, 
    //alt_clrbits_wordv((virtual_base + ( ( uint32_t ) (ALT_RSTMGR_PERMODRST_ADDR)& ( uint32_t )( HW_REGS_MASK ))), Alt_Rstmgr_Permodrst_Emac_Set_Msk[instance]);
    alt_clrbits_wordv(virtual_base, ( uint32_t )(ALT_RSTMGR_PERMODRST_ADDR)& ( uint32_t )( HW_REGS_MASK ), Alt_Rstmgr_Permodrst_Emac_Set_Msk[instance]);
    fprintf( stderr, "Hufei: emac deassert reset\n" );
    fflush(stderr);

    //stat = alt_read_word ( virtual_base + ( ( uint32_t )( ALT_EMAC1_GMAC_VER_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
	//fprintf( stderr, "SUCCESS: gmac eth1 version is %d\n",stat );
    //fflush(stderr);

    //
    //stat = alt_read_word ( virtual_base + ( ( uint32_t )(ALT_CLKMGR_PERPLL_EN_ADDR  ) & ( uint32_t )( HW_REGS_MASK ) ) );
	//fprintf( stderr, "CLKmanager: clock enable status are %d\n",stat );
    //fflush(stderr); 4095, confirmed, all1s

    stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_SYSMGR_EMAC_CTL_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    fprintf( stderr, "SUCCESS: system manager emac group's ctrl register is 0x %08x\n",stat );
    fflush(stderr);
    stat =  alt_read_word ( virtual_base + ( ( uint32_t )( ALT_SYSMGR_EMAC_L3MST_ADDR ) & ( uint32_t )( HW_REGS_MASK ) ) );
    fprintf( stderr, "SUCCESS: system manager emac group's L3MST register is 0x %08x\n",stat );
    fflush(stderr);
      
}   

void alt_eth_reinit_rxdesc(void* virtual_base, void* dma_virtual_base, alt_eth_emac_instance_t * emac)
{
    alt_eth_dma_set_rx_state(virtual_base,ALT_ETH_DISABLE, emac->instance); 
    alt_eth_setup_rxdesc(virtual_base,dma_virtual_base,emac);
    alt_eth_dma_set_rx_state(virtual_base,ALT_ETH_ENABLE, emac->instance); 
}

void alt_eth_setup_rxdesc(void* virtual_base,void* dma_virtual_base, alt_eth_emac_instance_t * emac)
{
    //Hufei: prior to the execution of this function, there is already statically
    //2 emac structs defined, because there are 2 emacs. And the pointer of one of
    //the emac is passed to this function, here the actual EMAC is *emac, for simplicity.
    int32_t i;
    //Hufei:create a variable rx_desc, a pointer that points to rx_desc type.
    alt_eth_dma_desc_t *rx_desc;
    //uint32_t offset;
    for (i = 0; i < NUMBER_OF_RX_DESCRIPTORS; i++)
    {
        //Hufei:rx_desc is a pointer, it takes the address of emac(pointer)'s member, an array of rx descriptors's
        //$i th element.
        rx_desc = &emac->rx_desc_ring[i];
        //Hufei: *emac's ith descriptor's buffer1_addr is given the address of the buffer's staring address of that block that 
        //belongs to the $i th buffer.
        rx_desc->buffer1_addr = (uint32_t) &emac->rx_buf[i * ETH_BUFFER_SIZE] - (uint32_t)dma_virtual_base + (uint32_t)(ONCHIP_RAM_BASE);
        //Hufei: *emac's ith descriptor's control_buffer_size set to a constant.
        rx_desc->control_buffer_size = ETH_DMARXDESC_RCH | ETH_BUFFER_SIZE;       
     
        //Hufei: *emac's ith descriptor's status bit set.
        rx_desc->status = ETH_DMARXDESC_OWN;     
        //Hufei: *emac's ith descriptor's next buffer address set as the next member of the rx_desc_ring array.
        rx_desc->buffer2_next_desc_addr = (uint32_t)&emac->rx_desc_ring[i+1] - (uint32_t)dma_virtual_base + (uint32_t)(ONCHIP_RAM_BASE);
        //Hufei: This is where the ring is created. the last member's next pointer points to the first
        //one.
        if (i == (NUMBER_OF_RX_DESCRIPTORS - 1))
        {
            rx_desc->buffer2_next_desc_addr = (uint32_t)&emac->rx_desc_ring[0] - (uint32_t)dma_virtual_base + (uint32_t)(ONCHIP_RAM_BASE);
        }           
    }
    //*Hufei: initialize some of the counters of emac.
    emac->rx_current_desc_number = 0;
    emac->rx_processed_desc_number = 0;
    emac->rxints = 0;
  
    /* Set RX Descriptor List Address Register */
    alt_eth_dma_set_rx_desc_addr(virtual_base,(uint32_t) &emac->rx_desc_ring[0] - (uint32_t)dma_virtual_base + (uint32_t)(ONCHIP_RAM_BASE), emac->instance); 
}

void alt_eth_setup_txdesc(void* virtual_base,void* dma_virtual_base, alt_eth_emac_instance_t * emac)
{
    int32_t i;
  
    alt_eth_dma_desc_t *tx_desc;
    uint32_t offset;
 

    for (i = 0; i < NUMBER_OF_TX_DESCRIPTORS; i++)
    {
        //emac is already at a known physical address now. but tx_desc is a virtual address. It's ok.
        tx_desc = &emac->tx_desc_ring[i];
        tx_desc->buffer1_addr = (uint32_t)NULL;
        offset = (uint32_t)&emac->tx_desc_ring[i+1] - (uint32_t)dma_virtual_base;
        offset += (uint32_t)(ONCHIP_RAM_BASE);
        //tx_desc->buffer2_next_desc_addr = (uint32_t)&emac->tx_desc_ring[i+1];
        tx_desc->buffer2_next_desc_addr = offset;

        tx_desc->status = 0;
        tx_desc->control_buffer_size = 0;
    
        if (i == (NUMBER_OF_TX_DESCRIPTORS - 1))
        {
            offset = (uint32_t)&emac->tx_desc_ring[0] - (uint32_t)dma_virtual_base;
            offset += (uint32_t)(ONCHIP_RAM_BASE);
            tx_desc->buffer2_next_desc_addr = offset;
        }      
    }

    emac->tx_current_desc_number = 0;
    emac->txints = 0;
  
    /* Set TX Descriptor List Address Register */
    offset = (uint32_t) &emac->tx_desc_ring[0] - (uint32_t)dma_virtual_base;
    offset += (uint32_t)(ONCHIP_RAM_BASE);
    //alt_eth_dma_set_tx_desc_addr(virtual_base,(uint32_t) &emac->tx_desc_ring[0], emac->instance);
    alt_eth_dma_set_tx_desc_addr(virtual_base, offset, emac->instance);
  
}

//ALT_STATUS_CODE alt_eth_irq_init(void* virtual_base, alt_eth_emac_instance_t * emac, alt_int_callback_t callback)
//{
//    
//    ALT_STATUS_CODE status = ALT_E_SUCCESS;    
//    
//    if (emac->instance==0) { emac->irqnum = ALT_INT_INTERRUPT_EMAC0_IRQ; }
//    if (emac->instance==1) { emac->irqnum = ALT_INT_INTERRUPT_EMAC1_IRQ; }
//         
//    /* Ethernet IRQ Callback */
//    status = alt_int_isr_register( emac->irqnum,
//                            callback,
//                            (void *)emac);
//
//    /* Configure the EMAC as Level. */
//    if (status == ALT_E_SUCCESS)
//    {
//        status = alt_int_dist_trigger_set(emac->irqnum,
//                                         ALT_INT_TRIGGER_AUTODETECT);
//    }
//   
//    /* Configure the EMAC priority */
//    if (status == ALT_E_SUCCESS)
//    {  
//        status = alt_int_dist_priority_set(emac->irqnum, 16);
//    }
//    
//    /* Set CPUs 0 and 1 as the target. */
//    if (status == ALT_E_SUCCESS)
//    {                    
//        status = alt_int_dist_target_set(emac->irqnum, 3);
//    }
//    
//    /* Enable the interrupt in the Distributor. */
//    if (status == ALT_E_SUCCESS)
//    {
//        status = alt_int_dist_enable(emac->irqnum);
//    }
//
//    return status;
//}

void alt_eth_irq_callback(void* virtual_base, uint32_t icciar, void * context)
{

    uint32_t status;
    alt_eth_emac_instance_t * emac;
   
    emac = context;
       
    /* Check to make sure this is a valid interrupt. */
    if (icciar != emac->irqnum) { return; }
              
    status = alt_eth_dma_get_status_reg(virtual_base,emac->instance) & emac->interrupt_mask;
                                         
    if (status & ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_NIE_SET_MSK)
    {
        alt_eth_dma_clear_status_bits(virtual_base,ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_NIE_SET_MSK, emac->instance);        
    }
    
    if (status & ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_TIE_SET_MSK)
    {
        emac->txints++;
        alt_eth_dma_clear_status_bits(virtual_base,ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_TIE_SET_MSK, emac->instance);        
    }
        
    if (status & ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_RIE_SET_MSK)
    {
        emac->rxints++;        
        alt_eth_dma_clear_status_bits(virtual_base,ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_RIE_SET_MSK, emac->instance);         
    }

}

/*  Ethernet API Functions  */
ALT_STATUS_CODE alt_eth_dma_mac_config(void* virtual_base,void* dma_virtual_base, alt_eth_emac_instance_t * emac)
{
    fprintf(stderr, "Hufei: ready to config the emac\n" );
    fflush(stdout);
    //alt_eth_stop(virtual_base,emac->instance);

    uint32_t tmpreg = 0, interrupt_mask;
    uint32_t alt_mac_config_reg_settings = 0;
    uint32_t phy_duplex_status, phy_speed;
    uint32_t physical_addr;
    //uint32_t dbg_sz = 0;
    ALT_STATUS_CODE status;  

    fprintf(stderr, "DEBUG: emac pointer = %p\n", (void*)emac);
    fflush(stderr);


    if (emac->instance > 2) { return ALT_E_ERROR; }        
    fprintf(stderr, "Hufei: correct instance number\n" );
    fflush(stderr);
    
    /* Reset the EMAC */
    alt_eth_reset_mac(virtual_base, emac->instance);
    fprintf(stderr, "Hufei: correctly reset EMAC\n" );
    fflush(stderr);
     
    /* Reset the PHY  */
    status = alt_eth_phy_reset(virtual_base,emac->instance);
    if (status != ALT_E_SUCCESS) { return status; }
    fprintf(stderr, "Hufei: correctly reset PHY\n" );
    fflush(stderr);   
    /* Configure the PHY */
    status = alt_eth_phy_config(virtual_base,emac->instance);
    if (status != ALT_E_SUCCESS) { return status; }    
    fprintf(stderr, "Hufei: correctly configured  PHY\n" );
    fflush(stderr);         
    /* Reset the Ethernet */
    status = alt_eth_software_reset(virtual_base,emac->instance);
    if (status != ALT_E_SUCCESS) { return status; }    
    fprintf(stderr, "Hufei: correctly reset ethernet software\n" );
    fflush(stderr);
        
    /* note: this does not mean Enhanced Descriptor Format which is always used in A10/S10 */
    #ifdef USE_ALTERNATE_DESCRIPTOR_SIZE          
        tmpreg=ALTX_EMAC_DMAGRP_BUS_MODE_ATDS_SET_MSK; /* Alternate Descriptor Size */
    #endif
    fprintf(stderr, "Hufei: phy routines done\n" );
    fflush(stderr);    
    /* Set the DMA Bus Mode Register */
    alt_write_wordv(virtual_base, ((uint32_t)ALTX_EMAC_DMAGRP_BUS_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[emac->instance]) & ( uint32_t )( HW_REGS_MASK )), 
        (tmpreg
          /*| ALTX_EMAC_DMAGRP_BUS_MODE_USP_SET_MSK      */     /* Use separate PBL */ 
          /*| ALTX_EMAC_DMAGRP_BUS_MODE_AAL_SET_MSK      */     /* Address Aligned Beats */
          /*| ALTX_EMAC_DMAGRP_BUS_MODE_EIGHTXPBL_SET(1) */
          /*| ALTX_EMAC_DMAGRP_BUS_MODE_PBL_SET(8)       */     /* Programmable Burst Length */
          /*| ALTX_EMAC_DMAGRP_BUS_MODE_RPBL_SET(8)      */     /* Programmable Burst Length */
            | ALTX_EMAC_DMAGRP_BUS_MODE_FB_SET_MSK              /* Fixed Burst */
        )); 

    //dbg_sz = sizeof(*emac);
    
    /* Initialize the tx and rx descriptors */
    alt_eth_setup_rxdesc(virtual_base,dma_virtual_base,emac);
    alt_eth_setup_txdesc(virtual_base,dma_virtual_base,emac);
    physical_addr=alt_eth_dma_get_curr_tx_desc_addr(virtual_base,emac->instance);
    fprintf(stderr, "DURINGST: current tx desc addr is  0x%08x\n", physical_addr);
    fflush(stderr);
    physical_addr=alt_eth_dma_get_curr_rx_desc_addr(virtual_base,emac->instance);
    fprintf(stderr, "DURINGST: current rx desc addr is  0x%08x\n", physical_addr);
    fflush(stderr);
    physical_addr=alt_eth_dma_get_curr_tx_buff_addr(virtual_base,emac->instance);
    fprintf(stderr, "DURINGST: current tx buff addr is  0x%08x\n", physical_addr);
    fflush(stderr);    
    physical_addr=alt_eth_dma_get_curr_rx_buff_addr(virtual_base,emac->instance);
    fprintf(stderr, "DURINGST: current rx buff addr is  0x%08x\n", physical_addr);
    fflush(stderr);    

    //fprintf(stderr, "Hufei: descriptors initialized, size is %d\n", dbg_sz );
    //fflush(stderr);      
    /* set the DMA OP Mode Regsiter */     
    alt_write_wordv(virtual_base, ((uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[emac->instance]))& ( uint32_t )( HW_REGS_MASK )),   
        (0 
         /*| ALTX_EMAC_DMAGRP_OPERATION_MODE_OSF_SET_MSK   */   /* Operate on Second Frame */ 
         /*| ALTX_EMAC_DMAGRP_OPERATION_MODE_TSF_SET_MSK   */   /* Transmit Store and Forward */
         /*| ALTX_EMAC_DMAGRP_OPERATION_MODE_RSF_SET_MSK   */   /* Receive Store and Forward */
         /*| ALTX_EMAC_DMAGRP_OPERATION_MODE_FTF_SET_MSK   */   /* Receive Store and Forward */         
        )); 
                                     
    interrupt_mask = ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_NIE_SET_MSK |
                     /*ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_AIE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_ERE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_FBE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_ETE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_RWE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_RSE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_RUE_SET_MSK |*/
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_RIE_SET_MSK |
                     /*ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_TUE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_OVE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_TJE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_UNE_SET_MSK |
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_TSE_SET_MSK |*/
                     ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_TIE_SET_MSK;              
 
     emac->interrupt_mask = interrupt_mask;
      
     /* clear the interrupt requests */
     alt_eth_dma_clear_status_bits(virtual_base,interrupt_mask, emac->instance);
     fprintf(stderr, "Hufei: clear interrupt status done\n" );
     fflush(stderr);   
     /* Enable Interrupts */    
     alt_eth_dma_set_irq_reg(virtual_base,interrupt_mask, ALT_ETH_ENABLE, emac->instance);                     
                     
     /* confirm that all previous transactions are complete */    
     if (alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&((uint32_t)(ALTX_EMAC_DMAGRP_AHB_OR_AXI_STATUS_ADDR(Alt_Emac_Dma_Grp_Addr[emac->instance]))))) != 0)
     {
        return ALT_E_ERROR;
     }
     
    /* Set the Gmac Configuration register */
    alt_mac_config_reg_settings = (ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_IPC_SET_MSK           /* Checksum Offload */
                                   | ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_JD_SET_MSK          /* Jabber Disable */
                                   | ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_PS_SET_MSK          /* Port Select = MII */
                                   | ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_BE_SET_MSK          /* Frame Burst Enable */
                                   | ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_WD_SET_MSK          /* Watchdog Disable */
                                   /*| ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_DO_SET_MSK  */
                                   );  
    
    /* Configure the MAC with the Duplex Mode fixed by the auto-negotiation process */
    status = alt_eth_phy_get_duplex_and_speed(virtual_base,&phy_duplex_status, &phy_speed, emac->instance);
    if (status != ALT_E_SUCCESS) { return status; }
    
    if (phy_duplex_status != ALT_ETH_RESET)
    {
        /* Set Ethernet duplex mode to Full-duplex following the auto-negotiation */
        alt_mac_config_reg_settings |= ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_DM_SET_MSK;  
    }
       
    /* Configure the MAC with the speed fixed by the auto-negotiation process */
    if (phy_speed == 100)
    {
        /* Set Ethernet speed to 100M following the auto-negotiation */ 
        alt_mac_config_reg_settings |= ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_FES_SET_MSK;  
        dprintf("Auto Negotiation speed = 100\n");       
    } 
    
    if (phy_speed == 1000)
    {
        /* Set Ethernet speed to 1G following the auto-negotiation */ 
        alt_mac_config_reg_settings |= ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_PS_SET_MSK;     
        dprintf("Auto Negotiation speed = 1000\n"); 
    }

    fprintf(stderr, "Hufei: the read PHY duplex status and speed are respectively %d and %d \n", phy_duplex_status, phy_speed );
    fflush(stderr);

    
    /* Read the MII Status Register to clear the changed flag */
    alt_eth_mac_get_mii_link_state(virtual_base,emac->instance);
    
    /* Disable MAC interrupts */
    alt_eth_mac_set_irq_reg(virtual_base,ALTX_EMAC_GMACGRP_INTERRUPT_STATUS_LPIIS_SET_MSK |   /* Disable Low Power IRQ */
                        ALTX_EMAC_GMACGRP_INTERRUPT_STATUS_TSIS_SET_MSK,         /* Disable Timestamp IRQ */
                        ALT_ETH_DISABLE, emac->instance); 
                        
    /* Set the Gmac Configuration Register */
    alt_write_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[emac->instance]))),
                   alt_mac_config_reg_settings);  
    
    /* Disable promiscuous mode */
    alt_replbits_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_FRAME_FILTER_ADDR(Alt_Emac_Addr[emac->instance]))),1, 0);  
       
    /* Initialize the ethernet irq handler */   
    //Hufei: let's forget about interrupt.
    //alt_eth_irq_init(virtual_base,emac, alt_eth_irq_callback);
    
    /* Start the receive and transmit DMA */
    //alt_eth_start(virtual_base,emac->instance);
    fprintf(stderr, "Hufei: ethernet not started\n" );
    fflush(stderr);       
    /* Return Ethernet configuration success */
    return ALT_E_SUCCESS;
}

void alt_eth_mac_set_tx_state(void* virtual_base,alt_eth_enable_disable_state_t new_state, uint32_t instance)
{ 
    if (instance > 2) { return; }
    
    if (new_state != ALT_ETH_DISABLE)
    {
        /* Enable the MAC transmission */
        alt_setbits_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[instance]))), 
                         ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_TE_SET_MSK);
    }
    else
    {
        /* Disable the MAC transmission */
        alt_clrbits_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[instance]))), 
                         ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_TE_SET_MSK);  
    }
}

void alt_eth_mac_set_rx_state(void* virtual_base,alt_eth_enable_disable_state_t new_state, uint32_t instance)
{ 
    if (instance > 2) { return; }
    
    if (new_state != ALT_ETH_DISABLE)
    {
        /* Enable the MAC reception */ 
        alt_setbits_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[instance]))), 
                         ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_RE_SET_MSK);
    }
    else
    {
        /* Disable the MAC reception */
        alt_clrbits_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[instance]))), 
                         ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_RE_SET_MSK);
    }
}

void alt_eth_start(void* virtual_base,uint32_t instance)

{
    uint32_t stat;
    stat=alt_read_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[instance]))));
    fprintf(stderr, "GMAC_CONFIG status before eth_start:  0x%08x\n", stat );
    fflush(stderr);


    stat = alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance])));
    fprintf(stderr, "DMA_OPMODE status before eth_start:  0x%08x\n", stat );
    fflush(stderr);

    stat = alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_STATUS_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
    fprintf(stderr, "DMA_STATUS status before eth_start:  0x%08x\n", stat );
    fflush(stderr);
    
    stat = alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_TRANSMIT_DESCRIPTOR_LIST_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])));
    fprintf(stderr,"DBG: Transmit descriptor addr to be read from dma is 0x%08x !\n",stat);
    fflush(stderr);

    stat = alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_RECEIVE_DESCRIPTOR_LIST_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])));
    fprintf(stderr,"DBG: the RX descriptor addr previously set to dma is 0x%08x !\n",stat);
    fflush(stderr);

    stat = alt_read_wordv ( virtual_base, ( ( uint32_t )(ALT_CLKMGR_PERPLL_EN_ADDR  ) & ( uint32_t )( HW_REGS_MASK ) ) );
	fprintf( stderr, "CLKmanager: clock enable status are, we will enable emac1 bit  0x%08x\n",stat );
    fflush(stderr);
    alt_setbits_wordv ( virtual_base, ( ( uint32_t )(ALT_CLKMGR_PERPLL_EN_ADDR  ) & ( uint32_t )( HW_REGS_MASK ) ) , (uint32_t)ALT_CLKMGR_PERPLL_EN_EMAC1CLK_SET_MSK); 
    /* Enable transmit state machine of the MAC for transmission on the MII */  
    alt_eth_mac_set_tx_state(virtual_base,ALT_ETH_ENABLE, instance);
    
    /* Flush Transmit FIFO */
    alt_eth_dma_flush_tx_fifo(virtual_base,instance);

    
    
    /* Enable receive state machine of the MAC for reception from the MII */  
    alt_eth_mac_set_rx_state(virtual_base,ALT_ETH_ENABLE, instance);

    stat=alt_read_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[instance]))));

    fprintf(stderr, "GMAC_CONFIG status:  0x%08x\n", stat );
    fflush(stderr);

    /* Start DMA transmission */
    alt_eth_dma_set_tx_state(virtual_base,ALT_ETH_ENABLE, instance); 
    
    /* Start DMA reception */
    alt_eth_dma_set_rx_state(virtual_base,ALT_ETH_ENABLE, instance); 
    
    alt_eth_delay(ETH_RESET_DELAY);  

    stat=alt_read_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_CONFIGURATION_ADDR(Alt_Emac_Addr[instance]))));
    fprintf(stderr, "GMAC_CONFIG status after eth_start:  0x%08x\n", stat );
    fflush(stderr);


    stat = alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance])));
    fprintf(stderr, "DMA_OPMODE status after eth_start:  0x%08x\n", stat );
    fflush(stderr);
    
    stat = alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_STATUS_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
    fprintf(stderr, "DMA_STATUS status after eth_start:  0x%08x\n", stat );
    fflush(stderr);

    stat = alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_TRANSMIT_DESCRIPTOR_LIST_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])));
    fprintf(stderr,"DBG: Transmit descriptor addr to be read from dma after eth_start is 0x%08x !\n",stat);
    fflush(stderr);

    stat = alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_RECEIVE_DESCRIPTOR_LIST_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])));
    fprintf(stderr,"DBG: the RX descriptor addr previously set to dma after eth_start is 0x%08x !\n",stat);
    fflush(stderr);
    
    
}

void alt_eth_stop(void* virtual_base,uint32_t instance)
{
    
    /* Stop DMA transmission */
    alt_eth_dma_set_tx_state(virtual_base,ALT_ETH_DISABLE, instance); 
    
    /* Stop DMA reception */
    alt_eth_dma_set_rx_state(virtual_base,ALT_ETH_DISABLE, instance);
     
    /* Disable transmit state machine of the MAC for transmission on the MII */  
    alt_eth_mac_set_tx_state(virtual_base,ALT_ETH_DISABLE, instance);
    
    /* Flush Transmit FIFO */
    alt_eth_dma_flush_tx_fifo(virtual_base,instance);
    
    /* Disable receive state machine of the MAC for reception from the MII */  
    alt_eth_mac_set_rx_state(virtual_base,ALT_ETH_DISABLE, instance);
          
    alt_eth_delay(ETH_RESET_DELAY);  
}

alt_eth_enable_disable_state_t alt_eth_mac_get_bpa_state(void* virtual_base,uint32_t instance)
{
    alt_eth_enable_disable_state_t bitstatus = ALT_ETH_DISABLE;
    
    if (instance > 2) { return bitstatus; }
    
    /* The Flow Control register should not be written to until this bit is cleared */
    if (ALTX_EMAC_GMACGRP_FLOW_CONTROL_FCA_BPA_GET(alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_FLOW_CONTROL_ADDR(Alt_Emac_Addr[instance]))))))
    {
        bitstatus = ALT_ETH_ENABLE;
    }
    else
    {
        bitstatus = ALT_ETH_DISABLE;
    }
    
    return bitstatus;
}

void alt_eth_mac_pause_ctrl_frame(void* virtual_base,uint32_t instance)  
{ 
    if (instance > 2) { return; }
    
    /* When Set In full duplex MAC initiates pause control frame */ 
    alt_setbits_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_FLOW_CONTROL_ADDR(Alt_Emac_Addr[instance]))), 
                     ALTX_EMAC_GMACGRP_FLOW_CONTROL_FCA_BPA_SET_MSK);

}

alt_eth_set_reset_state_t alt_eth_mac_get_mii_link_state(void* virtual_base,uint32_t instance)
{
    alt_eth_set_reset_state_t bitstatus = ALT_ETH_RESET;
    
    if (instance > 2) { return bitstatus; }    
    
    if (ALTX_EMAC_GMACGRP_SGMII_RGMII_SMII_CONTROL_STATUS_LNKSTS_GET(alt_read_wordv(virtual_base,(((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_SGMII_RGMII_SMII_CONTROL_STATUS_ADDR(Alt_Emac_Addr[instance]))))))
    {
        bitstatus = ALT_ETH_SET;
    }
    else
    {
        bitstatus = ALT_ETH_RESET;
    }
    
    return bitstatus;
}

void alt_eth_mac_set_bpa_state(void* virtual_base, alt_eth_enable_disable_state_t new_state, uint32_t instance)   
{  
    if (instance > 2) { return; }
    
    if (new_state != ALT_ETH_DISABLE)
    {
        /* Activate the MAC BackPressure operation */
        /* In Half duplex: during backpressure, when the MAC receives a new frame,
        the transmitter starts sending a JAM pattern resulting in a collision */
        alt_setbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_FLOW_CONTROL_ADDR(Alt_Emac_Addr[instance]))), 
                         ALTX_EMAC_GMACGRP_FLOW_CONTROL_FCA_BPA_SET_MSK);
    
    }
    else
    {
        /* Deactivate the MAC BackPressure operation */ 
        alt_clrbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_FLOW_CONTROL_ADDR(Alt_Emac_Addr[instance]))), 
                         ALTX_EMAC_GMACGRP_FLOW_CONTROL_FCA_BPA_SET_MSK);
    
    } 
}

alt_eth_set_reset_state_t alt_eth_mac_check_status_reg(void* virtual_base, uint32_t mac_bit_mask, uint32_t instance)
{
    alt_eth_set_reset_state_t bitstatus = ALT_ETH_RESET;
    
    if (instance > 2) { return bitstatus; }
    
    if (alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_INTERRUPT_STATUS_ADDR(Alt_Emac_Addr[instance])))) & mac_bit_mask)
    {
        bitstatus = ALT_ETH_SET;
    }
    else
    {
        bitstatus = ALT_ETH_RESET;
    }
    
    return bitstatus;
}

uint32_t alt_eth_mac_get_irq_status_reg(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return 0; }
    
    return alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_INTERRUPT_STATUS_ADDR(Alt_Emac_Addr[instance]))));
}

void alt_eth_mac_set_irq_reg(void* virtual_base, uint32_t mac_irq_mask, alt_eth_enable_disable_state_t new_state, uint32_t instance)
{
    if (instance > 2) { return; }
    
    if (new_state != ALT_ETH_DISABLE)
    {
        /* Enable the selected ETHERNET MAC interrupts */
        alt_clrbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_INTERRUPT_MASK_ADDR(Alt_Emac_Addr[instance]))), 
                         mac_irq_mask);
    }
    else
    {
        /* Disable the selected ETHERNET MAC interrupts */
        alt_setbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_INTERRUPT_MASK_ADDR(Alt_Emac_Addr[instance]))), 
                         mac_irq_mask);
    }
}

void alt_eth_mac_set_mac_addr(void* virtual_base,uint8_t *address, uint32_t instance)
{
    uint32_t tmpreg;
    
    if (instance > 2) { return; }    
      
    /* Calculate the selected MAC address high register */
    tmpreg = ((uint32_t)address[5] << 8) | (uint32_t)address[4];
    
    /* Load the selected MAC address high register */
    alt_write_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_ADDRESS0_HIGH_ADDR(Alt_Emac_Addr[instance]))), 
                   tmpreg);
    
    /* Calculate the selected MAC address low register */
    tmpreg = ((uint32_t)address[3] << 24) | ((uint32_t)address[2] << 16) | 
             ((uint32_t)address[1] << 8) | address[0];
                
     /* Load the selected MAC address low register */
    alt_write_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_ADDRESS0_LOW_ADDR(Alt_Emac_Addr[instance]))), tmpreg);
}

void alt_eth_mac_get_mac_addr(void* virtual_base,uint8_t *address, uint32_t instance)
{
    uint32_t tmpreg;
    
    if (instance > 2) { return; }    
      
    /* Get the selected MAC address high register */
    tmpreg = alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_ADDRESS0_HIGH_ADDR(Alt_Emac_Addr[instance]))));
    
     /* Calculate the selected MAC address buffer */
    address[5] = ((tmpreg >> 8) & (uint8_t)0xFF);
    address[4] = (tmpreg & (uint8_t)0xFF);
     
    /* Load the selected MAC address low register */
    tmpreg = alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_MAC_ADDRESS0_LOW_ADDR(Alt_Emac_Addr[instance]))));
    
    /* Calculate the selected MAC address buffer */
    address[3] = ((tmpreg >> 24) & (uint8_t)0xFF);
    address[2] = ((tmpreg >> 16) & (uint8_t)0xFF);
    address[1] = ((tmpreg >> 8 ) & (uint8_t)0xFF);
    address[0] = (tmpreg & (uint8_t)0xFF);
}

alt_eth_set_reset_state_t alt_eth_get_software_reset_status(void* virtual_base, uint32_t instance)
{
    alt_eth_set_reset_state_t bitstatus = ALT_ETH_RESET;
    uint32_t rval;
    uint32_t reg_addr;
    
    if (instance > 2) { return bitstatus; }    
    rval = alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_BUS_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
    reg_addr = ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_BUS_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]));
    
    if(ALTX_EMAC_DMAGRP_BUS_MODE_SWR_GET(alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_BUS_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))))))
    {
        bitstatus = ALT_ETH_SET;
        fprintf(stderr, "SW reset status: still in set mode %x at reg_addr %x\n",rval, reg_addr );
        fflush(stderr);
    }
    else
    {
        bitstatus = ALT_ETH_RESET;
        fprintf(stderr, "SW reset status: in reset mode %x at reg_addr %x\n",rval, reg_addr );
        fflush(stderr);
        
    }
    
    return bitstatus;
}

ALT_STATUS_CODE alt_eth_software_reset(void* virtual_base, uint32_t instance)
{
    unsigned int i;
    
    if (instance > 2) { return ALT_E_ERROR; }    
    
    /* Set the SWR bit: resets all MAC subsystem internal registers and logic */
    /* After reset all the registers holds their respective reset values */
    alt_setbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_BUS_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))), 
                     ALTX_EMAC_DMAGRP_BUS_MODE_SWR_SET_MSK);
                        
    /* Wait for the software reset to clear */
    for (i = 0; i < 10; i++)
    {
        alt_eth_delay(ETH_RESET_DELAY);
        if (alt_eth_get_software_reset_status(virtual_base,instance) == ALT_ETH_RESET)
        {
            break;
        }
    }
    fprintf(stderr,  "Software Reset: loop time i is %d \n" , i );
    fflush(stderr);
    if (i==10) { return ALT_E_ERROR; }
    
    return ALT_E_SUCCESS;
}

/******************************************************************************/                             
/*                           DMA and Descriptors functions                    */
/******************************************************************************/

uint32_t alt_eth_dma_get_rx_desc_frame_len(alt_eth_dma_desc_t *rx_dma_desc)
{
    /* Return the Receive desc frame length */
    return ((rx_dma_desc->status & ETH_DMARXDESC_FL) >> ETH_DMARXDESC_FRAME_LENGTHSHIFT);
}

uint32_t alt_eth_dma_get_status_reg(void* virtual_base, uint32_t instance)
{  

    if (instance > 2) { return 0; }
    
    return alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_STATUS_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
}

alt_eth_set_reset_state_t alt_eth_dma_check_status_reg(void* virtual_base, uint32_t dma_bit_mask, uint32_t instance)
{  
    alt_eth_set_reset_state_t bitstatus = ALT_ETH_RESET;
    uint32_t check_status;
    if (instance > 2) { return bitstatus; }  
    check_status = alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_STATUS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])))) & dma_bit_mask;
    fprintf(stderr,  "DMA_STATUS BIT ST is 0x%08x \n" , check_status );
    fflush(stderr);

    
    if (alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_STATUS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])))) & dma_bit_mask)
    {
        bitstatus = ALT_ETH_SET;
    }
    else
    {
        bitstatus = ALT_ETH_RESET;
    }
    
    return bitstatus;
}

void alt_eth_dma_clear_status_bits(void* virtual_base, uint32_t dma_bit_mask, uint32_t instance)
{
    if (instance > 2) { return; }
    
    /* Clear the selected ETHERNET DMA bit(s) */
    alt_write_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_STATUS_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))), dma_bit_mask);
} 

void alt_eth_dma_set_irq_reg(void* virtual_base, uint32_t dma_irq_mask, alt_eth_enable_disable_state_t new_state, uint32_t instance)
{
    if (instance > 2) { return; }
    
    if (new_state != ALT_ETH_DISABLE)
    {
        /* Enable the selected ETHERNET DMA interrupts */
        alt_setbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))), 
                         dma_irq_mask);
    }
    else
    {
        /* Disable the selected ETHERNET DMA interrupts */
        alt_clrbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_INTERRUPT_ENABLE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))), 
                         dma_irq_mask);
    }
}

void alt_eth_dma_flush_tx_fifo(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return; }
    
    /* Set the Flush Transmit FIFO bit */ 
    alt_setbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))), ALTX_EMAC_DMAGRP_OPERATION_MODE_FTF_SET_MSK);

    while( alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))) ) & (uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_FTF_SET_MSK)) {
        fprintf(stderr,  "FIFO not flushed yet and bit not cleared! \n");
        fflush(stderr);
   }
  
}

alt_eth_set_reset_state_t alt_eth_dma_get_tx_fifo_flush_state(void* virtual_base, uint32_t instance)
{   
    alt_eth_set_reset_state_t bitstatus = ALT_ETH_RESET;
    
    if (instance > 2) { return bitstatus; }    
    
    if (ALTX_EMAC_DMAGRP_OPERATION_MODE_FTF_GET(alt_read_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))))))
    {
        bitstatus = ALT_ETH_SET;
    }
    else
    {
        bitstatus = ALT_ETH_RESET;
    }
    
    return bitstatus; 
}

void alt_eth_dma_set_tx_state(void* virtual_base,alt_eth_enable_disable_state_t new_state, uint32_t instance)
{
    if (instance > 2) { return; }
    
    if (new_state != ALT_ETH_DISABLE)
    {
        /* Enable the DMA transmission */
        alt_setbits_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), 
                         ALTX_EMAC_DMAGRP_OPERATION_MODE_ST_SET_MSK);
    
    }
    else
    {
        /* Disable the DMA transmission */
        alt_clrbits_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), 
                         ALTX_EMAC_DMAGRP_OPERATION_MODE_ST_SET_MSK);
    
    }
}

void alt_eth_dma_set_rx_state(void* virtual_base,alt_eth_enable_disable_state_t new_state, uint32_t instance)
{ 
    if (instance > 2) { return; }
    
    if (new_state != ALT_ETH_DISABLE)
    {
        /* Enable the DMA reception */
        alt_setbits_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), 
                       ALTX_EMAC_DMAGRP_OPERATION_MODE_SR_SET_MSK);
    
    }
    else
    {
        /* Disable the DMA reception */
        alt_clrbits_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_OPERATION_MODE_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), 
                       ALTX_EMAC_DMAGRP_OPERATION_MODE_SR_SET_MSK);
    
    }
}

alt_eth_set_reset_state_t alt_eth_dma_check_overflow_counter_reg(void* virtual_base, uint32_t dma_overflow_mask, uint32_t instance)
{
    alt_eth_set_reset_state_t bitstatus = ALT_ETH_RESET;
    
    if (instance > 2) { return bitstatus; }    
       
    if (alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_MISSED_FRAME_AND_BUFFER_OVERFLOW_COUNTER_ADDR(Alt_Emac_Dma_Grp_Addr[instance])) & dma_overflow_mask))
    {
        bitstatus = ALT_ETH_SET;
    }
    else
    {
        bitstatus = ALT_ETH_RESET;
    }
    
    return bitstatus;
}

uint32_t alt_eth_dma_get_curr_tx_desc_addr(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return 0; }
    
    return ((uint32_t)alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_CURRENT_HOST_TRANSMIT_DESCRIPTOR_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
}

uint32_t alt_eth_dma_get_curr_rx_desc_addr(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return 0; }
    
    return ((uint32_t)alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_CURRENT_HOST_RECEIVE_DESCRIPTOR_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
}

uint32_t alt_eth_dma_get_curr_tx_buff_addr(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return 0; }
    
    return ((uint32_t)alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_CURRENT_HOST_TRANSMIT_BUFFER_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
}

uint32_t alt_eth_dma_get_curr_rx_buff_addr(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return 0; }
    
    return ((uint32_t)alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_CURRENT_HOST_RECEIVE_BUFFER_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance]))));
}

void alt_eth_dma_set_tx_desc_addr(void* virtual_base, uint32_t tx_desc_list_addr, uint32_t instance)
{
    if (instance > 2) { return; }

    fprintf(stderr,"DBG: the TX descriptor addr to be set to dma is 0x%08x !\n",tx_desc_list_addr);
    fflush(stderr);
    uint32_t rdval;

    
    alt_write_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_TRANSMIT_DESCRIPTOR_LIST_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), tx_desc_list_addr);
    rdval = alt_read_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_TRANSMIT_DESCRIPTOR_LIST_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])));
    fprintf(stderr,"DBG: double check the descriptor addr to be read from dma is 0x%08x !\n",rdval);
    fflush(stderr);
}

void alt_eth_dma_set_rx_desc_addr(void* virtual_base, uint32_t rx_desc_list_addr, uint32_t instance)
{
    if (instance > 2) { return; }
    fprintf(stderr,"DBG: the RX descriptor addr to be set to dma is 0x%08x !\n",rx_desc_list_addr);
    fflush(stderr);
    //uint32_t rdval;

   
    alt_write_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_RECEIVE_DESCRIPTOR_LIST_ADDRESS_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), rx_desc_list_addr);
}

void alt_eth_dma_resume_dma_tx(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return; }
    
    alt_write_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_TRANSMIT_POLL_DEMAND_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), 0);
}

void alt_eth_dma_resume_dma_rx(void* virtual_base, uint32_t instance)
{
    if (instance > 2) { return; }
    
    alt_write_wordv(virtual_base, ((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_DMAGRP_RECEIVE_POLL_DEMAND_ADDR(Alt_Emac_Dma_Grp_Addr[instance])), 0);
}

ALT_STATUS_CODE alt_eth_send_packet(void* virtual_base, void* dma_virtual_base, uint8_t * pkt, uint32_t len, uint32_t first, uint32_t last, alt_eth_emac_instance_t * emac)
{
    alt_eth_dma_desc_t *tx_desc;
    int32_t index=0;
    unsigned int i;
    int32_t paranoid=NUMBER_OF_TX_DESCRIPTORS+1;
    uint32_t physical_addr;
    //Look at the comparison, you will understand.
    tx_desc = &emac->tx_desc_ring[emac->tx_current_desc_number];
    physical_addr = (emac->tx_desc_ring[emac->tx_current_desc_number]).buffer1_addr;
    fprintf(stderr,"DBG: descriptor virtual address and what it has are  0x%08x and  0x%08x  !\n", (uint32_t)tx_desc, (uint32_t)physical_addr);
    fflush(stderr);          
    //This gets added to revert it back to virtual address so it can be used to deref.
    //tx_desc += (uint32_t)(dma_virtual_base);    
    //fprintf(stderr,"DBG: the address plus dma virtual base is 0x%08x !\n",(uint32_t)tx_desc );
    //fflush(stderr);          
    uint32_t *p = (uint32_t *)emac;
    uint32_t n = sizeof(*emac) / sizeof(uint32_t);

    /* Check if it is a free descriptor.  */
    if (tx_desc->status & ETH_DMATXDESC_OWN) 
    {
        /* Buffer is still owned by device.  */
        fprintf(stderr,"No free tx descriptors!\n");
        fflush(stderr);
        return(ALT_E_ERROR);
    }
    
    /* check if len is too large */
    if (len >= ETH_BUFFER_SIZE)
    {
        return(ALT_E_ERROR);
    }
    
    /* Copy data to local buffer   */
    for (i = 0; i < len; i++)
    {
        *(uint8_t *)(emac->tx_buf + (emac->tx_current_desc_number * ETH_BUFFER_SIZE) + i) = *(pkt + i);
        //fprintf(stderr,"DBG: the byte copied is %c !\n",*(pkt+i));
        //fflush(stderr);        
    }

    //for (i=0;i!=sizeof(emac->tx_buf);i++) {
    //    fprintf(stderr,"DBG: double check the chars 0x%c !\n",emac->tx_buf[i] );
    //    fflush(stderr);  
    //}



    /* set the buffer pointer */
    tx_desc->buffer1_addr = (uint32_t)&emac->tx_buf[emac->tx_current_desc_number * ETH_BUFFER_SIZE]-(uint32_t)dma_virtual_base+(uint32_t)(ONCHIP_RAM_BASE);
        fprintf(stderr,"DBG: the buffer1_addr is %x !\n", tx_desc->buffer1_addr);
        fflush(stderr);         
    /* Set the buffer size.  */
    tx_desc->control_buffer_size = (len & ETH_DMATXDESC_TBS1);
        fprintf(stderr,"DBG: the control_buffer_size is %x !\n", tx_desc->control_buffer_size);
        fflush(stderr);     
        
    //for (i = 0; i < n; i++) {
    //    fprintf(stderr, "DBG[%zu]: 0x%08x\n", i, p[i]);
    //    fflush(stderr);
    //}


    
#ifdef USE_ENHANCED_DMA_DESCRIPTORS
    tx_desc->status =   ETH_DMATXDESC_TCH;       
     
    /* Set the Descriptor's FS bit.  */
    if (first) { tx_desc->status |=  (ETH_DMATXDESC_FS | ETH_DMATXDESC_CIC_TCPUDPICMP_FULL); }
    
    /* set the Descriptor's LS and IC bit.  */
    if (last)  { tx_desc->status |=  ( ETH_DMATXDESC_LS | ETH_DMATXDESC_IC); }
#else    
    tx_desc->control_buffer_size |=   ETH_DMATXDESC_TCH;     
    
    /* Set the Descriptor's FS bit.  */
    if (first) { tx_desc->control_buffer_size |=  (ETH_DMATXDESC_FS | ETH_DMATXDESC_CIC_TCPUDPICMP_FULL); }
    
    /* set the Descriptor's LS and IC bit.  */
    if (last)  { tx_desc->control_buffer_size |=  ( ETH_DMATXDESC_LS | ETH_DMATXDESC_IC); }
#endif 

    if (last)  { index = emac->tx_current_desc_number; }

    /* Set the current index to the next descriptor.  */
    emac->tx_current_desc_number = (emac->tx_current_desc_number + 1);
    if (emac->tx_current_desc_number >= NUMBER_OF_TX_DESCRIPTORS) { emac->tx_current_desc_number=0; }      
    
    /* if this is the last descriptor, set the chain's owned bits to owned by hardware */
    if (last)
    {
        /* paranoid will never get to 0.  Its just here for non human paranoid error checkers */
        while (paranoid--)  
        {
            tx_desc = &emac->tx_desc_ring[index];
            
            if (tx_desc->status & ETH_DMATXDESC_OWN)
            {
                /* tx buffer error, re-initialize and return error*/
                //dprintf("Send packet error!\n");     
                fprintf(stderr,"Send packet error!\n");
                fflush(stderr);

                alt_eth_dma_set_tx_state(virtual_base,ALT_ETH_DISABLE, emac->instance); 
                alt_eth_dma_flush_tx_fifo(virtual_base,emac->instance);
                alt_eth_setup_txdesc(virtual_base,dma_virtual_base,emac);
                alt_eth_dma_set_tx_state(virtual_base,ALT_ETH_ENABLE, emac->instance); 
                return ALT_E_ERROR;
            }
         
            /* Set OWN bit.  */
            tx_desc->status |= ETH_DMATXDESC_OWN;

#ifdef USE_ENHANCED_DMA_DESCRIPTORS            
            if (tx_desc->status & ETH_DMATXDESC_FS) { break; }
#else
            if (tx_desc->control_buffer_size & ETH_DMATXDESC_FS) { break; }
#endif            
            index--;
            if (index < 0) { index=NUMBER_OF_TX_DESCRIPTORS-1; }
        } 
       
        /* If the DMA transmission is suspended, resume transmission.  */

        if (alt_eth_dma_check_status_reg(virtual_base,ALTX_EMAC_DMAGRP_STATUS_TS_SET_MSK,emac->instance))
        {         
            /* Clear TBUS ETHERNET DMA flag */
            alt_eth_dma_clear_status_bits(virtual_base,ALTX_EMAC_DMAGRP_STATUS_TS_SET_MSK,emac->instance);
            
            /* Resume DMA transmission */
            alt_eth_dma_resume_dma_tx(virtual_base,emac->instance);
        }
    }   
    
    //for (i=0;i!=sizeof(*emac)/4;i=i+4) {
    //    fprintf(stderr,"DBG: double check the chars in the emac struct 0x%08x !\n",*(uint32_t*)(emac+i) );
    //    fflush(stderr);  
    //}

    //physical_addr=alt_eth_dma_get_curr_tx_desc_addr(virtual_base,emac->instance);
    //fprintf(stderr, "ST: current tx desc addr is  0x%08x\n", physical_addr);
    //fflush(stderr);
    //physical_addr=alt_eth_dma_get_curr_rx_desc_addr(virtual_base,emac->instance);
    //fprintf(stderr, "ST: current rx desc addr is  0x%08x\n", physical_addr);
    //fflush(stderr);
    //physical_addr=alt_eth_dma_get_curr_tx_buff_addr(virtual_base,emac->instance);
    //fprintf(stderr, "ST: current tx buff addr is  0x%08x\n", physical_addr);
    //fflush(stderr);    
    //physical_addr=alt_eth_dma_get_curr_rx_buff_addr(virtual_base,emac->instance);
    //fprintf(stderr, "ST: current rx buff addr is  0x%08x\n", physical_addr);
    //fflush(stderr);    

    for (i = 0; i < n; i++) {
        fprintf(stderr, "DBG[%zu]: 0x%08x\n", i, p[i]);
        fflush(stderr);
    }
    //re-toggle st bit of dma controller.
    alt_eth_start(virtual_base,emac->instance);


    physical_addr=alt_eth_dma_get_curr_tx_desc_addr(virtual_base,emac->instance);
    fprintf(stderr, "ST: current tx desc addr is  0x%08x\n", physical_addr);
    fflush(stderr);
    physical_addr=alt_eth_dma_get_curr_rx_desc_addr(virtual_base,emac->instance);
    fprintf(stderr, "ST: current rx desc addr is  0x%08x\n", physical_addr);
    fflush(stderr);
    physical_addr=alt_eth_dma_get_curr_tx_buff_addr(virtual_base,emac->instance);
    fprintf(stderr, "ST: current tx buff addr is  0x%08x\n", physical_addr);
    fflush(stderr);    
    physical_addr=alt_eth_dma_get_curr_rx_buff_addr(virtual_base,emac->instance);
    fprintf(stderr, "ST: current rx buff addr is  0x%08x\n", physical_addr);
    fflush(stderr);    


    return ALT_E_SUCCESS;
}
                
ALT_STATUS_CODE alt_eth_get_packet(void* virtual_base,void* dma_virtual_base,uint8_t * pkt, uint32_t * len, alt_eth_emac_instance_t * emac)
{
    static int numrxpackets=0;
    alt_eth_dma_desc_t * desc;
    uint32_t size=0,rx_search_desc_number,packet_end=0,packet_start=0,wrap,i;
    
    if (emac->instance > 2) { return ALT_E_ERROR; }    
    
    /* If the DMA reception is suspended, resume transmission.  */
#ifdef ALT_RX_RESUME    
    if (alt_eth_dma_check_status_reg(ALTX_EMAC_DMAGRP_STATUS_RS_SET_MSK,emac->instance))
    {
        /* Clear TBUS ETHERNET DMA flag */
        alt_eth_dma_clear_status_bits(ALTX_EMAC_DMAGRP_STATUS_RS_SET_MSK,emac->instance);

        /* Resume DMA transmission */
        alt_eth_dma_resume_dma_rx(virtual_base,emac->instance);
    }
#endif    
 
    rx_search_desc_number=emac->rx_processed_desc_number;
    wrap=rx_search_desc_number;
    desc=&emac->rx_desc_ring[rx_search_desc_number];
    while ((desc->status & ETH_DMARXDESC_OWN)==0)
    {
        if (desc->status & ETH_DMARXDESC_FS)  {  packet_start++; }
        
        if (desc->status & ETH_DMARXDESC_LS)
        { 
            packet_end=1;
            break;
        };
        
        rx_search_desc_number++;
        if (rx_search_desc_number == NUMBER_OF_RX_DESCRIPTORS) { rx_search_desc_number = 0; }
        desc=&emac->rx_desc_ring[rx_search_desc_number];
        if (rx_search_desc_number==wrap) {
           dprintf("Error: Rx buffer wrap, End of Packet not found.\n");
           alt_eth_reinit_rxdesc(virtual_base,dma_virtual_base,emac);
           return ALT_E_ERROR;
        }
    }
    if (packet_end==0) { 
        /* no packet available */
        return ALT_E_ERROR; 
    }  
    
    if (packet_start != 1)
    {
        dprintf("Rx Packet Error, %d Packet Starts found\n",packet_start);
        alt_eth_reinit_rxdesc(virtual_base,dma_virtual_base,emac);
        return ALT_E_ERROR;
    }
    
    if (alt_eth_dma_check_status_reg(virtual_base,ALTX_EMAC_DMAGRP_STATUS_RU_SET_MSK, emac->instance))
    {      
        dprintf("Rx Unavailable Error\n");
        alt_eth_dma_clear_status_bits(virtual_base,ALTX_EMAC_DMAGRP_STATUS_RU_SET_MSK, emac->instance); 
        alt_eth_reinit_rxdesc(virtual_base,dma_virtual_base,emac);
        return ALT_E_ERROR;
    } 
    
    if (alt_eth_dma_check_status_reg(virtual_base,ALTX_EMAC_DMAGRP_STATUS_OVF_SET_MSK, emac->instance))
    {
        dprintf("Rx OverFlow Error\n");
        alt_eth_reinit_rxdesc(virtual_base,dma_virtual_base,emac);
        alt_eth_dma_clear_status_bits(virtual_base,ALTX_EMAC_DMAGRP_STATUS_OVF_SET_MSK, emac->instance);
        return ALT_E_ERROR;
    }     
        
    /* A complete packet is available, process it */   
    desc=&emac->rx_desc_ring[emac->rx_processed_desc_number];   
    while ((desc->status & ETH_DMARXDESC_OWN)==0)
    {
        emac->rx_processed_desc_number++;
        if (emac->rx_processed_desc_number == NUMBER_OF_RX_DESCRIPTORS) { emac->rx_processed_desc_number = 0; }
        
        if (desc->status & ETH_DMARXDESC_LS)
        { 
            size=((desc->status >> ETH_DMARXDESC_FRAME_LENGTHSHIFT) & ETH_DMARXDESC_RBS1);  
            for (i = 0; i < size; i++)
            {
                *(pkt + i) = *(uint8_t *)((uintptr_t)desc->buffer1_addr + i);
            }
            desc->status = ETH_DMARXDESC_OWN;            
            break;
        };
        
        desc->status = ETH_DMARXDESC_OWN;        
        desc=&emac->rx_desc_ring[emac->rx_processed_desc_number];
    }
    
    *len = size;
    
    numrxpackets++;
    if ((numrxpackets & 0x1fff)==0) 
    {
#ifdef ALT_DEBUG_ETHERNET
        dprintf("numrxpkts=%d numrxints=%d numtxints=%d missed=%d ovmiss=%d\n",
          numrxpackets,emac->rxints,emac->txints,
          (uint32_t)alt_read_wordv(virtual_base, (uint32_t)(ALTX_EMAC_DMAGRP_MISSED_FRAME_AND_BUFFER_OVERFLOW_COUNTER_ADDR(Alt_Emac_Dma_Grp_Addr[emac->instance])) & 0xffff,
          ((uint32_t)alt_read_wordv(virtual_base, (uint32_t)(ALTX_EMAC_DMAGRP_MISSED_FRAME_AND_BUFFER_OVERFLOW_COUNTER_ADDR(Alt_Emac_Dma_Grp_Addr[emac->instance])) >> 17) & 0x7ff);
#endif          
    }
              
    alt_eth_mac_check_mii_link_status(virtual_base,emac->instance);
       
    return ALT_E_SUCCESS;   
}

void alt_eth_mac_check_mii_link_status(void* virtual_base, uint32_t instance)
{
    uint32_t status;
    
    /* Read the MAC Status to determine if the link changed */
    status = alt_eth_mac_get_irq_status_reg(virtual_base,instance);
    
    /* Interrupt on PHY status change.  */
    if(status & ALTX_EMAC_GMACGRP_INTERRUPT_STATUS_RGSMIIIS_SET_MSK)
    {
        dprintf("PHY STATUS CHANGE\n");
        
        /* If link is up, we need to restart the negotiation process */
        if (alt_eth_mac_get_mii_link_state(virtual_base,instance))
        {
            /* may need to implement this later */
            dprintf("Need to regonotiate\n");
        }
    }
}

//try create a tx_poll to see if it does something.
//void alt_eth_dma_tx_poll(void* virtual_base, uint32_t instance)
//{
//    if (instance > 2) { return; }
//    
//    if (new_state != ALT_ETH_DISABLE)
//    {
//        /* Enable the selected ETHERNET MAC interrupts */
//        alt_clrbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_INTERRUPT_MASK_ADDR(Alt_Emac_Addr[instance]))), 
//                         mac_irq_mask);
//    }
//    else
//    {
//        /* Disable the selected ETHERNET MAC interrupts */
//        alt_setbits_wordv(virtual_base, (((uint32_t)(HW_REGS_MASK))&(uint32_t)(ALTX_EMAC_GMACGRP_INTERRUPT_MASK_ADDR(Alt_Emac_Addr[instance]))), 
//                         mac_irq_mask);
//    }
//}
