#include <stdio.h>
#include "hdmi_tx.h"

extern i2c_instance_t g_i2c_instance_hdmitx;
static i2c_instance_t * sensor1_i2c = &g_i2c_instance_hdmitx;
#define COREI2C_IMX1_BASE_ADDR        0x70001000UL
void HDMI_I2C_INIT()
{
    I2C_init( sensor1_i2c, COREI2C_IMX1_BASE_ADDR, 0x70, I2C_PCLK_DIV_256 );

}
static i2c_status_t status;
//write_read
static i2c_status_t i2c_write_read_hdmi(uint8_t serial_addr,uint16_t write_length,uint16_t read_length,uint16_t * tx_buffer,uint16_t * rx_buffer) {

    I2C_write_read(sensor1_i2c,
                           serial_addr,
                           tx_buffer,
                           write_length,
                           rx_buffer,
                           read_length,
                           I2C_RELEASE_BUS);
            status = I2C_wait_complete(sensor1_i2c,I2C_NO_TIMEOUT );


    return status;
}
void i2c_write_read_hdmi_tx_edid_0( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R,uint8_t *edid){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x00;
    i2c_write_read_hdmi(0x50,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);

    for (int i = 0; i < 128; i++) {
            edid[i] = rx_buffer_write_read[i];
            }
    tx_buffer_write_read[0]=0x80;
        i2c_write_read_hdmi(0x50,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
        for (int i = 128; i < 256; i++) {
            edid[i] = rx_buffer_write_read[i-128];
            }
}
void i2c_write_read_hdmi_tx_sink_version( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x01;
    //i2c_write_hdmi(tx_buffer_write_read,tx_buffer_write_read,54);
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);

}
void i2c_write_read_hdmi_tx_source_version( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x02;
    tx_buffer_write_read[1]=0x01;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);

}
void i2c_write_read_hdmi_tx_scdc( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x20;
    tx_buffer_write_read[1]=0x03;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);

}
void i2c_write_read_hdmi_tx_scdc_disable( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x20;
    tx_buffer_write_read[1]=0x00;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);

}
/* Reads SCDC register 0x21 (Scrambler Status). Returns the read byte via
 * *data_out so caller can print / process. Pass NULL to ignore. */
void i2c_write_read_hdmi_tx_scdc_scr( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R, uint8_t *data_out){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x21;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
    if (data_out != NULL) {
        *data_out = rx_buffer_write_read[0];
    }
}

/* Reads SCDC register 0x40 (Status / clock lock + channel lock bits). Returns
 * the read byte via *data_out so caller can print / process. Pass NULL to
 * ignore.
 *   bit[0] = Clock_Detected, bit[1..3] = Ch0..Ch2_Locked */
void i2c_write_read_hdmi_tx_scdc_clk( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R, uint8_t *data_out){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x40;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
    if (data_out != NULL) {
        *data_out = rx_buffer_write_read[0];
    }
}
//frl
void i2c_write_read_hdmi_tx_scdc_40( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R,uint8_t *scdc_40 ){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x40;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
    *scdc_40 = *rx_buffer_write_read;

}
void i2c_write_read_hdmi_tx_scdc_31( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R , uint8_t LANE_SPEED){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x31;
    tx_buffer_write_read[1]=LANE_SPEED;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
}
void i2c_write_read_hdmi_tx_scdc_10( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R,uint8_t *scdc_40 ){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
        uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
        uint8_t  write_length_wr = DATA_LENGTH_WR_W;
        uint8_t  read_length_wr = DATA_LENGTH_WR_R;
        tx_buffer_write_read[0]=0x10;
        i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
        *scdc_40 = *rx_buffer_write_read;
}
void i2c_write_read_hdmi_tx_scdc_41( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R,uint8_t *scdc_40 ){
        uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
        uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
        uint8_t  write_length_wr = DATA_LENGTH_WR_W;
        uint8_t  read_length_wr = DATA_LENGTH_WR_R;
        tx_buffer_write_read[0]=0x41;
        i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
        *scdc_40 = *rx_buffer_write_read;
}
void i2c_write_read_hdmi_tx_scdc_42( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R,uint8_t *scdc_40 ){
            uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
            uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
            uint8_t  write_length_wr = DATA_LENGTH_WR_W;
            uint8_t  read_length_wr = DATA_LENGTH_WR_R;
            tx_buffer_write_read[0]=0x42;
            i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);
            *scdc_40 = *rx_buffer_write_read;
}
void i2c_write_read_hdmi_tx_scdc_10_w_up( uint8_t DATA_LENGTH_WR_W, uint8_t DATA_LENGTH_WR_R, uint8_t DATA){
    uint8_t tx_buffer_write_read[DATA_LENGTH_WR_W];
    uint8_t rx_buffer_write_read[DATA_LENGTH_WR_R];
    uint8_t  write_length_wr = DATA_LENGTH_WR_W;
    uint8_t  read_length_wr = DATA_LENGTH_WR_R;
    tx_buffer_write_read[0]=0x10;
    tx_buffer_write_read[1]=DATA;
    i2c_write_read_hdmi(0x54,write_length_wr,read_length_wr,tx_buffer_write_read,rx_buffer_write_read);

}
