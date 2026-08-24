
# **SPARK**
**SPARK**, or **Smart Power Allocation and Regulation Kit**, is my custom power distribution board, designed for powering electronic devices in the field. It is primarily designed to serve as the power distribution board for my broader project, **TOM** (**Thrust-O-Matic**), which is my self designed rocket motor testing system. 

Despite being primarily made for powering a thrust stand, I intentionally designed **SPARK** to be a standalone unit, which can pull its own weight in any situation, where you might need multiple 24V rails in the field, such as with weather stations or other remote monitoring devices, off-grid communication nodes, irrigation systems and other similar use cases.

### FEATURES
**SPARK** is based on the TPS274C65 high-side power switch IC, controlled by the STM32G0, and accompanied by other ICs for stuff like power monitoring (INA226), reverse polarity protection (LM74700) and RS-422/RS-485 communication. (SIT3491) 

**SPARK** either uses 2x 12V SLA batteries in series, or any available 24V rail as it's power supply. It has 4x 24V outputs, which can be independently current controlled, and each output channel has a variety of safety features, such as OVP, UVP, OCP, SCP and RCB. It also features input protection in the form of a reverse polarity blocking circuity, which protects both **SPARK** and downstream devices, in the case of user error during wiring of the input. The input is also fused by a standard automotive blade fuse, allowing for easy replacement.

With every output channel enabled, each of them can provide up to 1.6A of current, and with only two channels enabled, each can provide a maximum of 2.45A, allowing **SPARK** to power relatively current hungry devices. Each output channel has 2x indicator LEDs (green and red), which can be configured to show a number of states, although intended primarily for ON/OFF(or fault) indication.

**SPARK** contains builtin RS-422/RS-485 communication, which allows it to communicate using either of the aforementioned standards in a highly flexible manner. It can be configured to run at either full or half-duplex, and in a point-to-point or daisy-chain configuration, with a toggleable termination resistor, allowing for placement anywhere on an RS-422/RS-485 bus. This allows **SPARK** to seamlessly integrate into already existing systems, where a control board or PLC can then control each output channel independently. An RJ45 connector allows for use of ethernet cables for this purpose. Ethernet cables are cheap, widely available and already come with twisted pairs and shielding, so they are perfect for this application. It does come with a 100Ω characteristic impedance, rather than the 120Ω, which would be preffered, but at low distances and datarates, this isn't an issue, and the tradeoff is worth it.

**SPARK** also includes a power monitoring function, allowing for the total power consumption of both **SPARK** and connected systems to be measured, as well as allowing for accurate SOC measurements, if using a battery pack.

**SPARK** is also completely programmable with an exposed SWD header, meaning you can make your own firmware and program it yourself.

### USAGE
You need to connect **SPARK** to a 24V input, be it battery or bus, and then turn on the power switch. All outputs are disabled by default. To enable and configure them, you need to connect **SPARK** to a PLC or other control system via the onboard RS-422/RS-485 interface, and send the appropriate commands. Possible configurations include:

- A PWM mode, although it is very limited, due to it's low switching frequency of around 2kHz. Despite this, it still allows for things such as: 
    - Solenoid valve current modulation, to limit the power draw once the valve is pulled in 
    - Resistive heating element regulation
    - Coarse LED or indicator light brightness control
- Independent current limiting of each output channel, ranging from 290mA to 2.45A. You can also configure a dual current limit, which allows you to set a higher initial current limit, to accomodate for the current draw of capacitor charging, and then go down to a lower current limit for continuous operation.
- Fault handling behavior:
    - Latch mode - After a fault event, the respective output channel stays disabled, until a command is sent to reenable it
    - Auto-retry mode- After a fault event, the output channel will attempt to restart itself
- Status LED control - configure under what conditions do the status LEDs turn on or off

**SPARK** also reports data back via the communication interface. Which data is reported can be configured. The reported data includes:
- Per-channel load current monitoring
- Per-channel output voltage monitoring 
- Per-channel internal FET temperature monitoring 
- Per-channel overcurrent or short-to-ground event monitoring
- Per-channel thermal shutdown monitoring
- Per-channel thermal warning
- Per-channel short-to-supply monitoring
- Per-channel reverse current fault monitoring
- Supply voltage monitoring

### Why I made **SPARK**
I have long been a fan of space and rocketry, and in ninth grade, I made my first solid fuel rocket motors. They worked fairly well, but I had no way of measuring their performance or consistency accross each motor. So I set out to build a thrust stand. I had designed TOM V1 for the **Hackclub Highway YSWS program**, but it was unfortunately not approved, due to me forgetting to include some files in the repo. Undeterred, I set out to design a better version of TOM. 

The main difference between V1 and V2 is the board separation. V1 had all of the circuitry on a single PCB, which is an issue both due to vibration transferring to the board during a test fire (although this could be fixed with vibrational dampers), and the possibility of a motor explosion damaging the delicate electronics via overpressure. So for V2 I decided to separate the boards, to increase the survivability of the entire system. 

The lifeblood of any electronic system is it's power, so I decided to start the V2 by designing the power distribution board. The initial requirements were 4x output channels, a 24V output voltage to minimize resistive losses and voltage drop across lengths of cable, and the ability to set current limits for each subsystem. During development of the power distribution board though, I realized it would make more sense to make the power distribution board an independent unit, which could be used for other things than just the thrust stand, thus **SPARK** was born.

I think I met all of my requirements very well, and am overall happy with the design. It could definitely be improved, if I had more time, but in this state, it's more than good enough.



### SCHEMATIC

![SCHEMATIC1](https://cdn.hackclub.com/01a03170-d09f-7dc7-a7ee-6afdff9528d1/_6a33ebfe-165a-4eb4-acf6-b724225d2334_.png)
![SCHEMATIC2](https://cdn.hackclub.com/01a03170-d419-7916-b4a4-62a1776c3359/_2ed9468c-96b1-44e2-b860-31383af43796_.png)

### PCB 2D
![PCB_FRONT](https://cdn.hackclub.com/01a03178-49df-77ac-b827-432830415ccb/_47d2a55e-0f2a-4dee-adbd-9f1660c6d076_.png)
![PCB_BACK](https://cdn.hackclub.com/01a03178-4d52-7ae3-a0ff-bac268424f5e/image.png)
![PCB_WHOLE](https://cdn.hackclub.com/01a03178-5079-7f26-8d41-8c8ca72e202c/_36e5cb11-312f-4b4e-968f-f450dd50b210_.png)
### PCB 3D RENDERS
![PCB_FRONT_RENDER](https://cdn.hackclub.com/01a03178-5445-78c5-bced-999437b088c2/_ba2516be-d908-476c-8e15-841c98dd0d99_.png)
![PCB_BACK_RENDER](https://cdn.hackclub.com/01a03178-57b4-7b55-b2d4-fe02fe8290e0/_d18fe1a9-42da-4d6b-b545-40766534b833_.png)
![PCB_ANGLED_RENDER](https://cdn.hackclub.com/01a03178-5b38-7094-a8cd-5cfd04c4631a/_67ed4ae0-d999-4832-b59d-86acbcdad1fd_.png)

### LCSC BOM

|PART NUMBER          |MANUFACTURER      |LCSC PART #|PART                     |PRICE PER UNIT|MOQ|AMOUNT|TOTAL COST (USD)|TOTAL COST (CZK)|
|---------------------|------------------|-----------|-------------------------|--------------|---|------|----------------|----------------|
|DMT6007LFG-7         |DIODES            |C2802568   |REVERSE POLARITY N-MOSFET|$1,97         |1  |1     |$1,97           |41,91 Kč        |
|JTD7550-40V          |JTD               |C49308286  |5V LDO (for RS-422 line) |$0,03         |20 |20    |$0,58           |12,37 Kč        |
|0297010.WXNV         |Littelfuse        |C151094    |FUSE                     |$0,11         |5  |5     |$0,57           |12,21 Kč        |
|178.6764.0001        |Littelfuse        |C142933    |FUSE HOLDER              |$1,76         |1  |1     |$1,76           |37,36 Kč        |
|SM712-02HTG          |Littelfuse        |C172881    |RS-422 TVS DIODE         |$0,41         |5  |1     |$0,41           |8,79 Kč         |
|SMF30CA              |Littelfuse        |C3720992   |TVS DIODE (24V LINE)     |$0,14         |5  |5     |$0,68           |14,35 Kč        |
|RC01133              |RCH               |C708616    |RJ45 CONNECTOR           |$0,21         |5  |5     |$1,05           |22,28 Kč        |
|SIT3491EESD          |SIT               |C496617    |RS-422/RS-485 TRANSCEIVER|$0,53         |1  |1     |$0,53           |11,36 Kč        |
|SMQS-03R-TP          |SM Switch         |C5299504   |3P SPST DIP SWITCH       |$0,17         |5  |5     |$0,84           |17,85 Kč        |
|SMQS-01B-TP          |SM Switch         |C5299513   |1P SPST DIP SWITCH       |$0,18         |1  |1     |$0,18           |3,83 Kč         |
|STM32G031K8U6        |STMicroelectronics|C432207    |MCU                      |$1,99         |1  |1     |$1,99           |42,31 Kč        |
|INA226AIDGSR         |Texas Instruments |C49851     |POWER MONITOR IC         |$0,87         |1  |1     |$0,87           |18,57 Kč        |
|LM74700QDBVRQ1       |Texas Instruments |C2941042   |IDEAL DIODE CONTROLLER   |$0,93         |1  |1     |$0,93           |19,67 Kč        |
|LMR33630AQRNXRQ1     |Texas Instruments |C1850374   |BUCK REGULATOR           |$0,63         |1  |1     |$0,63           |13,39 Kč        |
|TPS274C65ASHRHAR     |Texas Instruments |C36619787  |POWER SWITCH             |$6,46         |1  |1     |$6,46           |137,34 Kč       |
|WSD4066DN33          |Winsok Semicon    |C377861    |RCB MOSFET               |$0,32         |1  |2     |$0,64           |13,51 Kč        |
|PZ127V-12-14-H10-0680|XFCN              |C51889444  |14P HEADER               |$0,06         |10 |10    |$0,63           |13,42 Kč        |
|XL-3216SURC          |XINGLIGHT         |C965822    |RED LED                  |$0,01         |50 |50    |$0,51           |10,84 Kč        |
|XL-3216SYGC          |XINGLIGHT         |C965826    |GREEN LED                |$0,01         |50 |50    |$0,59           |12,44 Kč        |
|XR1040-220M          |XR                |C5307652   |INDUCTOR 22uH            |$0,15         |5  |5     |$0,75           |15,89 Kč        |
|0603C0G101J250NT     |AIDE CAPACITOR    |C49326289  |CAPACITOR 100p (25V)     |$0,01         |50 |50    |$0,53           |11,16 Kč        |
|TCC0603X7R105K250CT  |CCTC              |C380328    |CAPACITOR 1u (25V)       |$0,02         |50 |50    |$0,87           |18,50 Kč        |
|2F01MC105X3M9D0      |GYZ               |C54824972  |CAPACITOR 1u (50V)       |$0,01         |50 |50    |$0,57           |12,12 Kč        |
|RVT1H470M0607        |Honor Elec        |C3349      |CAPACITOR 47u (50V)      |$0,04         |20 |20    |$0,73           |15,43 Kč        |
|CGA0603X7R224K500JT  |HRE               |C6119835   |CAPACITOR 220n (50V)     |$0,01         |50 |50    |$0,49           |10,31 Kč        |
|GRM31CR71H475KA12L   |muRata            |C77096     |CAPACITOR 4.7u (50V)     |$0,19         |5  |5     |$0,97           |20,56 Kč        |
|GCM188R71H104KA57J   |muRata            |C3011652   |CAPACITOR 100n (50V)     |$0,01         |100|100   |$1,40           |29,76 Kč        |
|GRM31CR60J107ME39L   |muRata            |C77085     |CAPACITOR 100u (6.3V)    |$0,24         |5  |5     |$1,22           |26,01 Kč        |
|GRM21BR71C475KE51K   |muRata            |C2203601   |CAPACITOR 4.7u (16V)     |$0,05         |10 |10    |$0,50           |10,65 Kč        |
|RM2512FBR008GM       |LIZ               |C5154825   |RESISTOR 8mΩ             |$0,07         |10 |10    |$0,66           |13,99 Kč        |
|1RC0603J0103         |SAE               |C54531638  |RESISTOR 10k             |$0,00         |100|100   |$0,18           |3,83 Kč         |
|HP05W3J0820T5E       |UNI-ROYAL         |C2759220   |RESISTOR 82Ω             |$0,00         |100|100   |$0,33           |7,02 Kč         |
|CRCW0603100KFKEC     |VISHAY            |C5369222   |RESISTOR 100k            |$0,00         |100|100   |$0,31           |6,59 Kč         |
|CRCW060343K2FKEA     |VISHAY            |C843954    |RESISTOR 43.2k           |$0,00         |100|100   |$0,42           |8,93 Kč         |
|CRCW0603120RFKEA     |VISHAY            |C844736    |RESISTOR 120Ω            |$0,00         |100|100   |$0,47           |9,99 Kč         |
|AC0603FR-7W4K7L      |YAGEO             |C5936495   |RESISTOR 4.7k            |$0,01         |100|100   |$0,60           |12,76 Kč        |
|TOTAL COST           |                  |           |                         |              |   |      |$32,80          |697,30 Kč       |

### OTHER BOM
|PART NUMBER         |MANUFACTURER      |LINK                |PART                   |PRICE PER UNIT|MOQ|AMOUNT|TOTAL COST (USD)|TOTAL COST (CZK)|
|--------------------|------------------|--------------------|-----------------------|--------------|---|------|----------------|----------------|
|GX12 MALE 2P PANEL  |GCC               |[HADEX](https://www.hadex.cz/p/d575-gx12-konektor-2p-panelovy-zavit-z-obou-stran?searchLogID=838758)|GX12 MALE 2P PANEL     |$0,48         |1  |8     |$3,84           |81,64 Kč        |
|GX12 FEMALE 2P CABLE|GCC               |[HADEX](https://www.hadex.cz/p/d576-gx12-zdirka-2p-na-kabel?searchLogID=838758)|GX12 FEMALE 2P CABLE   |$0,52         |1  |8     |$4,16           |88,44 Kč        |
|PCB                 |JLCPCB            |N/A                 |PCB                    |$35,00        |1  |1     |$35,00          |744,10 Kč       |
|POWER CABLE         |N/A               |[ALIEXPRESS](https://www.aliexpress.com/item/1005009585046871.html)          |20AWG, 2C, SHIELDED, 5m|$10,82        |1  |1     |$10,82          |230,03 Kč       |
|STLINK-V3MINIE      |STMicroelectronics|[Farnell](https://cz.farnell.com/stmicroelectronics/stlink-v3minie/debugger-prog-probe-32bit-arm/dp/3953430)             |SWD PROGRAMMER         |$27,71        |1  |1     |$27,71          |589,11 Kč       |
|WA1250|WESTINGHOUSE|ANY RETAILER|MAIN SLA BATTERY|$15,54|1  |2  |$31,08 |660,76 Kč  |
|  TOTAL COST    |            |            |                |      |   |   |$112,61|2 394,09 Kč|

In addition, I would assume about 15USD for shipping from different retailers. This comes out to a final cost of 160USD. Which includes the batteries and the SWD programmer, the board itself is about 100USD.
