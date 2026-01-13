#include "iic.h"

// I2C Address Space - PACMAN Rev 4


#define ADDR_BAD          0b0001110  // Non-existent address
#define ADDR_DAC          0b0001100  // AD5677 DAC for VDDD and VDDA TILES 1-8


#define ADDR_MUX          0b1001100  // MAX14661 for TILES 1-8

#define AD5677_BASE_REG   0x30
#define AD5677_NUM_CHAN   16


#define ADDR_ADC_DDA       0b1000000    // INA220 for TILE 1
#define INA220_REG_I       0x1        // Shunt Voltage Register
#define INA220_REG_V       0x2        // BUS Voltage Register
#define ADDR_ADC_VDDA_TILES 1
// Two VDDD ADC per tile, incrementing address one per two tiles:
#define ADDR_ADC_DDD       0b1001000  // ADS1219 for TILES 1+2
#define ADDR_MUX           0b1001100  // MAX14661 for TILES 1-8
#define ADS1219_RESET      0x06
#define ADS1219_CFG        0x40
#define ADS1219_MUX_VDDD   0x80
#define ADS1219_MUX_IDDD   0x60
#define ADS1219_START      0x08
#define ADS1219_READY      0x24
#define ADS1219_RDATA      0x10


void check_iic(){}

void iic_set_vdda(hw_u32_t chan, hw_u32_t val) {
    if (chan >= 8) return; // Only 8 tile channels
    //0x30 Write to DAC channel 0
    //0x31 Write to DAC channel 1
    hw_u8_t reg = AD5677_BASE_REG + chan*2;
    hw_u8_t buf[2];
    buf[0] = (val >> 8) & 0xFF;
    buf[1] = val & 0xFF;

    iic_write(ADDR_DAC, reg, buf, 2);
}

void iic_set_vddd(hw_u32_t chan, hw_u32_t val) {
    if (chan >= 8) return; // Only 8 tile channels

    hw_u8_t reg = AD5677_BASE_REG + chan*2 + 1;
    hw_u8_t buf[2];
    buf[0] = (val >> 8) & 0xFF;
    buf[1] = val & 0xFF;

    iic_write(ADDR_DAC, reg, buf, 2);
}



hw_u32_t iic_vsense_vddd(hw_u32_t addr_offset, hw_u32_t mux_offset) {
  hw_u8_t addr = ADDR_ADC_DDD    + addr_offset;
  hw_u8_t mux  = ADS1219_MUX_VDDD + mux_offset;
  hw_u8_t buf[4];
  hw_u8_t rbit = 0;

  
  printf("ads1219_mon_vddd:  addr: 0x%x mux: 0x%x\r\n", addr, mux);
  //1.Reset
  iic_write(addr, ADS1219_RESET, NULL, 0);
  //2.Wrte config register
  iic_write(addr, ADS1219_CFG, &mux, 1);
  //3.Start
  iic_write(addr, ADS1219_START, NULL, 0);
  //4.write reg,check if ready
  for (int k = 0; k < 100; k++) {
    iic_repeated_read(addr, ADS1219_READY, buf, 1);
    rbit = (buf[0] >> 7) & 0x1;
    if (rbit == 1) break;
    usleep(1000);
  }
  printf("ads1219_mon_vddd:  ready bit: %u\r\n", (unsigned)rbit);
  // 5. Read data.
  iic_repeated_read(addr, ADS1219_RDATA, buf, 3);

  uint32_t val = (buf[0] << 16) | (buf[1] << 8) | buf[2];
  return val;
}

hw_u32_t iic_isense_iddd(hw_u32_t addr_offset, hw_u32_t mux_offset) {
  hw_u8_t addr = ADDR_ADC_DDD    + addr_offset;
  hw_u8_t mux  = ADS1219_MUX_IDDD + mux_offset;
  hw_u8_t buf[4];
  hw_u8_t rbit = 0;
  printf("ads1219_mon_iddd:  addr: 0x%x mux: 0x%x\r\n", addr, mux);
    //1.Reset
  iic_write(addr, ADS1219_RESET, NULL, 0);
  //2.Wrte config register
  iic_write(addr, ADS1219_CFG, &mux, 1);
  //3.Start
  iic_write(addr, ADS1219_START, NULL, 0);
  //4.write reg,check if ready
  for (int k = 0; k < 100; k++) {
    iic_repeated_read(addr, ADS1219_READY, buf, 1);
    rbit = (buf[0] >> 7) & 0x1;
    if (rbit == 1) break;
    usleep(1000);
  }
  printf("ads1219_mon_vddd:  ready bit: %u\r\n", (unsigned)rbit);
  // 5. Read data.
  iic_repeated_read(addr, ADS1219_RDATA, buf, 3);

  uint32_t val = (buf[0] << 16) | (buf[1] << 8) | buf[2];
  return val;
}

hw_u32_t iic_mon_vdda_mv(hw_u32_t chan) {
    if (chan >= 8) return 0; // Report only for tiles 0-7
    hw_u8_t addr = ADDR_ADC_DDA  + chan;
    hw_u8_t buf[2];
    iic_read(addr, INA220_REG_V, buf, 2);  
    uint32_t val = (buf[0] << 8) | buf[1];
    return 4 * (val >> 3);
}


hw_u32_t iic_mon_vddd_mv(hw_u32_t chan){
  if (chan >= 8) return 0; // Report only for tiles 0-7
  printf("ads1219_mon_vddd:  tile: %u\r\n", (unsigned)(chan + 1));
  uint32_t dn = iic_vsense_vddd(chan/2, 0x40 *(chan%2));
  return   dn * 0.000476837;
}

hw_u32_t iic_mon_idda_ma(hw_u32_t chan) {
    if (chan >= 8) return 0; // Report only for tiles 0-7
    hw_u8_t addr = ADDR_ADC_DDA  + chan;
    hw_u8_t buf[2];
    iic_read(addr, INA220_REG_I, buf, 2);  
    uint32_t val = (buf[0] << 8) | buf[1];
    return (val*10e-6/0.02)*1000;
}

hw_u32_t iic_mon_iddd_ma(hw_u32_t chan){
  if (chan >= 8) return 0; // Report only for tiles 0-7
  printf("ads1219_mon_iddd:  tile: %u\r\n", (unsigned)(chan + 1));
  uint32_t dn = iic_isense_iddd(chan/2, 0x40 *(chan%2));
  return  dn * 0.000476837 ;
}


hw_u32_t iic_mon_vboard_mv(hw_u32_t chan){
  printf("bad reading !");
  return 0;
}

hw_u32_t iic_mon_iboard_ma(hw_u32_t chan){
  printf("bad reading !");
  return 0;
}


hw_u32_t iic_mon_probe_dn(){
  printf("bad reading !");
  return 0;
}




hw_u32_t iic_mon_vdda(hw_u32_t chan) {
    //if (chan > 11) return 0; // Only 12 channels

    //const uint32_t full_scale = 9000; // 9 V full scale

    //hw_u8_t addr = ADDR_ADC_TILES + (chan / 2);
    //hw_u8_t reg  = PAC1944_REG_VOLT_BASE + PAC1944_OFFSET_VDDA + 2 * (chan % 2);
    //hw_u8_t buf[2];

    // Configure single-shot mode
    //hw_u8_t cfg[2] = { PAC1944_SINGLE_SHOT_CFG, 0x00 };
    //iic_write(addr, 1, cfg, 2);

    // Refresh twice
    //iic_write(addr, 0, NULL, 0);
    //usleep(5000);
    //iic_write(addr, 0, NULL, 0);
    //usleep(5000);

    // Read the output register
    //iic_write(addr, reg, NULL, 0);
    //iic_read(addr, reg, buf, 2);

    //uint32_t val = (buf[0] << 8) | buf[1];
    printf("not used !");
    return 0;
}

hw_u32_t iic_mon_vddd(hw_u32_t chan) {
  //  if (chan > 11) return 0; // Only 12 channels

  //  const uint32_t full_scale = 9000; // 9 V full scale
  //  hw_u8_t addr = ADDR_ADC_TILES + (chan / 2);
  //  hw_u8_t reg  = PAC1944_REG_VOLT_BASE + PAC1944_OFFSET_VDDD + 2 * (chan % 2);
  //  hw_u8_t buf[2];

    // Configure single-shot mode
  //  hw_u8_t cfg[2] = { PAC1944_SINGLE_SHOT_CFG, 0x00 };
  //  iic_write(addr, 1, cfg, 2);

    // Refresh twice
  //  iic_write(addr, 0, NULL, 0);
  //  usleep(5000);
  //  iic_write(addr, 0, NULL, 0);
  //  usleep(5000);

    // Read the output register
  //  iic_write(addr, reg, NULL, 0);
  //  iic_read(addr, reg, buf, 2);

  //  uint32_t val = (buf[0] << 8) | buf[1];
    printf("not used !");
    return 0;
}

hw_u32_t iic_mon_idda(hw_u32_t chan) {
    //if (chan > 11) return 0; // Only 12 channels

    //const uint32_t full_scale = FULLSCALE_TILE_MA;

    //hw_u8_t addr = ADDR_ADC_TILES + (chan / 2);
    //hw_u8_t reg  = PAC1944_REG_CURR_BASE + PAC1944_OFFSET_VDDA + 2 * (chan % 2);
    //hw_u8_t buf[2];

    // Configure single-shot mode
    //hw_u8_t cfg[2] = { PAC1944_SINGLE_SHOT_CFG, 0x00 };
    //iic_write(addr, 1, cfg, 2);

    // Refresh twice
    //iic_write(addr, 0, NULL, 0);
    //usleep(5000);
    //iic_write(addr, 0, NULL, 0);
    //usleep(5000);

    // Read the output register
    //iic_write(addr, reg, NULL, 0);
    //iic_read(addr, reg, buf, 2);

    //uint32_t val = (buf[0] << 8) | buf[1];
    printf("not used !");
    return 0;
}

hw_u32_t iic_mon_iddd(hw_u32_t chan) {
    //if (chan > 11) return 0; // Only 12 channels

    //const uint32_t full_scale = FULLSCALE_TILE_MA; // 100 mV / 20 mR = 5 A full scale
    //hw_u8_t addr = ADDR_ADC_TILES + (chan / 2);
    //hw_u8_t reg  = PAC1944_REG_CURR_BASE + PAC1944_OFFSET_VDDD + 2 * (chan % 2);
    //hw_u8_t buf[2];

    // Configure single-shot mode
    //hw_u8_t cfg[2] = { PAC1944_SINGLE_SHOT_CFG, 0x00 };
    //iic_write(addr, 1, cfg, 2);

    // Refresh twice
    //iic_write(addr, 0, NULL, 0);
    //usleep(5000);
    //iic_write(addr, 0, NULL, 0);
    //usleep(5000);

    // Read the output register
    //iic_write(addr, reg, NULL, 0);
    //iic_read(addr, reg, buf, 2);

    //uint32_t val = (buf[0] << 8) | buf[1];
    printf("not used !");
    return 0;
}

hw_u32_t get_mux_code(hw_u32_t val){
  const hw_u32_t switch_disabled = 0x10;
  if (val == 0)
    return switch_disabled;       // disable switch
  if ((val >= 1) && (val <= 16))
    return val - 1;               // select TILE
  //if (val == 11)
  //  return 0xb;                   // select DAC
  printf("get_mux_code: unsupported value: 0x%x (%d)\n", val, val);
  return switch_disabled;
}

void iic_set_muxa(hw_u32_t val){
  const hw_u8_t reg = 0x14;
  const hw_u8_t nbytes = 1;
  hw_u32_t code = get_mux_code(val);

  hw_u8_t buf[1] = { (hw_u8_t)code };

  iic_write(ADDR_MUX, reg, buf, nbytes);

}

void iic_set_muxb(hw_u32_t val){
  const hw_u8_t reg = 0x15;
  const hw_u8_t nbytes = 1;
  hw_u32_t code = get_mux_code(val);

  hw_u8_t buf[1] = { (hw_u8_t)code };

  iic_write(ADDR_MUX, reg, buf, nbytes);

}
