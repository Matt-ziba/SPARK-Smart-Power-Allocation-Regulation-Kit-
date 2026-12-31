# **SPARK**
**SPARK**, or **Smart Power Allocation and Regulation Kit**, is my custom power distribution development board, designed for the development of systems, where you need to power multiple electronic devices in a controlled and safe manner, in a highly customizable and adaptable package. It is primarily designed to serve as the power distribution board for my broader project, **TOM** (**Thrust-O-Matic**), which is my self designed rocket motor testing system. 

Despite being primarily made for powering a thrust stand, I intentionally designed **SPARK** to be a standalone unit, which can pull its own weight in any situation, where you might need multiple current regulated and protected 24V rails.

# **FEATURES**
**SPARK** is based on the TPS274C65 high-side power switch IC, controlled by the STM32G0, and accompanied by other ICs for stuff like power monitoring (INA226), reverse polarity protection (LM74700) and RS-422/RS-485 communication (SIT3491). 

## **Supply**
**SPARK** can take an input voltage from 12V to 24V, although it was designed with 24V in mind, so use 12V at your own risk! It can be powered from a standard supply, or from batteries, in which case, the power monitoring circuitry can also provide accurate SOC information, but there is no onboard charging circuitry, so the battery supply needs to be charged externally.

The input is fused by a standard automotive blade fuse, allowing for easy replacement, and it is also protected by reverse polarity blocking circuity, which protects both **SPARK** and downstream devices, in the case of user error during wiring of the input.

## **Output**
SPARK has 4x 24V outputs, which can be independently current controlled, and each output channel has a variety of safety features, such as OVP, UVP, OCP, SCP and RCB.

With every output channel enabled, each of them can provide up to 1.6A of current, and with only two channels enabled, each can provide a maximum of 2.45A, allowing **SPARK** to power relatively current hungry devices.

Each of the **SPARK** output channels can be configured with a wide array of functions, the most notable of them include: 
- A low frequency PWM mode, capable of running at a maximum of around 2kHz. This allows for things like:
    - Solenoid valve current modulation, to limit the power draw once the valve is pulled in.
    - Resistive heating element control.
    - Coarse LED or indicator light brightness control.
- Independent current limiting of each output channel, ranging from 290mA to 2.45A. You can also configure a dual current limit, which allows you to set a higher initial current limit, to accomodate for the current draw of capacitor charging, and then go down to a lower current limit for continuous operation.
- Paralleling multiple output channels together, in order to deliver a higher output current to a downstream device. When all four channels are paralleled together, you can reach a maximum output current of about 6.4A. Even during paralleling, all protections are still functional.

You can also control how **SPARK** will handle fault events on each individual output channel. You can configure the fault handling behavior in two modes:
-  A latch mode - After a fault event, the respective output channel stays disabled, until a command is sent to reenable it.
- An auto-retry mode - After a fault event, the output channel will attempt to restart itself automatically.

**SPARK** is also capable of the following:
- Per-channel load current monitoring
- Per-channel output voltage monitoring 
- Per-channel internal FET temperature monitoring 
- Per-channel overcurrent or short-to-ground event monitoring
- Per-channel thermal shutdown monitoring
- Per-channel thermal warning
- Per-channel short-to-supply monitoring
- Per-channel reverse current fault monitoring
- Supply voltage monitoring

Last but not least, there are 8x 1206 LEDs positioned at the output terminations, which are mainly intended for channel state indication (ON/OFF), but can be programmed to toggle during whatever event the user wants. The default configuration for these is 4x green (yellow green, because emerald green has too high of a forward voltage) and 4x red LEDs, but they can potentially be replaced with LEDs of other colors, as long as their forward voltage doesn't exceed around 2.7V (You also have to change R25 (for D18, D20, D22 and D24) and R26 (for D19, D21, D23 and D25) accordingly. The average current flowing through each LED will be (3.3V/R)/4.

## **Connectivity**
**SPARK** was designed with connectivity and modularity in mind, and thus features multiple interfaces for communication with either control systems, or peripheral devices.

### **RS-422/RS-485**
**SPARK** contains builtin RS-422/RS-485 transceiver circuitry, which allows it to communicate using either of the aforementioned standards in a highly flexible manner. It can be configured to run at either full or half-duplex, and in a point-to-point or daisy-chain configuration, with a toggleable termination resistor, allowing for placement anywhere on an RS-422/RS-485 bus. This allows **SPARK** to seamlessly integrate into already existing systems, where a control board or PLC can then control each output channel independently. 

An RJ45 connector allows for use of ethernet cables for this purpose. Ethernet cables are cheap, widely available and already come with twisted pairs and shielding, so they are perfect for this application. It does come with a 100Ω characteristic impedance, rather than the 120Ω, which would be preferred, but at low distances and datarates, this isn't an issue, and the tradeoff is worth it. 

If you use SPARK in conjunction with a PLC, then you will probably need to terminate your own cable, or just cut off the RJ45 connector off one end of the cable. You can also omit soldering the RJ45 connector, and either solder wires from a cable directly to the pads, or use a panel mount connector, which you solder with short wires to the pads.

A version of the board, with a spring terminal RS-422/RS-485 I/O connection might be made in the future.

The RS-422/RS-485 interface can be used with Modbus, DNP3, HLDC or other proprietary protocols. It's up to the user to program their preferred protocol into their firmware.

### **Peripheral UART and I2C interface**
**SPARK** contains UART and I2C headers tied to the board's MCU. This allows for connecting of peripheral devices. Such as WiFi or Bluetooth enabled HAT devices, or control boards and other devices in the case of the UART header. And displays, extra memory, rtc chips or I/O expanders and other devices in the case of the I2C header.

This makes **SPARK** highly versatile and customizable, and offers the user the ability to adapt **SPARK** to their precise needs.

## **Power monitoring**
**SPARK** includes a power monitoring IC (INA226), allowing for the total power consumption of both **SPARK** and connected systems to be measured. If using a battery supply, this also allows for accurate SOC readings.

## **USAGE**
After assembling and programming the board via the SWD header (designed mainly for the STLINK-V3MINIE, but you can use any SWD programming tool), you just connect power to it and then use the features in a manner defined by your firmware. 

The firmware included in the repo is meant as a very bare bones implementation of individual features, and needs improvement to actually be viable during actual use. You can make your own firmware, or try to work with the provided base. If you do not want to use the included firmware base, the repo contains the .ioc file needed for making your own firmware from the ground up.

In order to use the RS-422/485 transceiver, you need to firstly configure the DIP switch for your mode of operation. The below table shows the DIP switch positions of each of the 4 operation modes:

|DIP SWITCH POSITIONS                 |1  |2  |3  |4  |5  |6  |
|-------------------------------------|---|---|---|---|---|---|
|HALF DUPLEX (NO TERMINATION RESISTOR)|0  |0  |0  |1  |1  |1  |
|HALF DUPLEX (TERMINATION RESISTOR)   |0  |1  |0  |1  |1  |1  |
|FULL DUPLEX (NO TERMINATION RESISTOR)|1  |0  |1  |0  |0  |0  |
|FULL DUPLEX (TERMINATION RESISTOR)   |1  |1  |1  |0  |0  |0  |


*More documentation is currently being worked on.*

### **Why I made **SPARK****
I have long been a fan of space and rocketry, and in ninth grade, I made my first solid fuel rocket motors. They worked fairly well, but I had no way of measuring their performance or consistency accross each motor. So I set out to build a thrust stand. I had designed TOM V1 for the **Hackclub Highway YSWS program**, but it was unfortunately not approved, due to me forgetting to include some files in the repo. Undeterred, I set out to design a better version of TOM. 

The main difference between V1 and V2 is the board separation. V1 had all of the circuitry on a single PCB, which is an issue both due to vibration transferring to the board during a test fire (although this could be fixed with vibrational dampers), and the possibility of a motor explosion damaging the delicate electronics via overpressure. So for V2 I decided to separate the boards, to increase the survivability of the entire system. 

The lifeblood of any electronic system is it's power, so I decided to start the V2 by designing the power distribution board. The initial requirements were 4x output channels, a 24V output voltage to minimize resistive losses and voltage drop across lengths of cable, and the ability to set current limits for each subsystem. During development of the power distribution board though, I realized it would make more sense to make the power distribution board an independent unit, which could be used for other things than just the thrust stand, thus **SPARK** was born.

While designing **SPARK**, I often would think about how to implement a feature I wanted, and inadvertently got an idea for a different feature. So what started as a simple PDB, eventually evolved into what **SPARK** is now. Despite not needing half of the features that I packed into **SPARK**, I still decided to include them, because the goal changed from "Just a PDB which works", to a capable, highly adaptable PDB, which could be used basically anywhere I would ever want to use it, and which could potentially be used by other people as well.



## **SCHEMATIC**

![SCHEMATIC1](https://cdn.hackclub.com/01a05afd-a5ab-7ee4-967c-e5a2be07fbbf/_ae90cd8e-55d1-432d-b93a-e552523398f0_.png)
![SCHEMATIC2](https://cdn.hackclub.com/01a05afd-a8ab-73ef-bee6-cf986fa55169/_93ff8669-9a27-43c9-942f-0379300dfc18_.png)

## **PCB 2D**
![PCB_COMPONENTS](https://cdn.hackclub.com/01a05ae8-8e24-7f53-a5ba-e95690745660/_bbceba20-5474-4223-86f3-e255aed6dea2_.png)
![PCB_TOP_SIGNAL](https://cdn.hackclub.com/01a05ae8-9147-79b3-909a-28ec05ba07ea/_9b63a2ec-f448-41fe-ba83-d9c7e9f55cd8_.png)
![PCB_GND](https://cdn.hackclub.com/01a05ae8-9456-7b07-8801-0e7abc207b98/_df946fc3-d12d-48b0-afe3-9c71f547dfeb_.png)
![PCB_POWER](https://cdn.hackclub.com/01a05ae8-97a6-734a-96d5-b9ff0e855513/_bae297af-0cdc-48b4-87b5-785c3d69e596_.png)
![PCB_BOTTOM_SIGNAL](https://cdn.hackclub.com/01a05ae8-9a83-7523-bf83-9f39239c5957/_bed66f75-d960-4cc7-b3f0-e03a6682bd1d_.png)
## **PCB 3D RENDERS**
![PCB_FRONT_RENDER](https://cdn.hackclub.com/01a05aec-617c-7e3c-85ac-4298540d6adb/_0915f898-5594-49d5-bed9-db8e73617cf9_.png)
![PCB_BACK_RENDER](https://cdn.hackclub.com/01a05aec-64da-7aa1-bc62-8eb4bdefa34f/_4b3072e1-f191-4e95-98be-b9fec7c7fca0_.png)
![PCB_ANGLED_RENDER](https://cdn.hackclub.com/01a05afd-ab8b-706f-8823-2bd1b990cea4/_dc86e8dd-4550-488d-9207-7bd397bf473d_.png)

## **BILL OF MATERIALS**
|PART NUMBER                          |MANUFACTURER|LCSC PART #|PART|PRICE PER UNIT|MIN. ORDER|AMOUNT|TOTAL COST (USD)|TOTAL COST (CZK)|LINK                                               |
|-------------------------------------|------------|-----------|----|--------------|----------|------|----------------|----------------|---------------------------------------------------|
|0287010.PXCN                         |Littelfuse  |C142683    |FUSE|0,11          |5         |5     |0,53            |11,19           |https://www.lcsc.com/product-detail/C142683.html   |
|XF-508P-A-B                          |XFCN        |C19727304  |FUSE HOLDER|0,26          |5         |5     |1,31            |27,78           |https://www.lcsc.com/product-detail/C19727304.html |
|DMT6007LFG-7                         |DIODES      |C2802568   |REVERSE POLARITY N-MOSFET|1,97          |1         |1     |1,97            |41,91           |https://www.lcsc.com/product-detail/C2802568.html  |
|INA226AIDGSR                         |TI          |C49851     |POWER MONITOR IC|0,87          |1         |1     |0,87            |18,57           |https://www.lcsc.com/product-detail/C49851.html    |
|JTD7550-40V                          |JTD         |C49308286  |5V LDO (for RS-422 line)|0,03          |20        |20    |0,58            |12,37           |https://www.lcsc.com/product-detail/C49308286.html |
|LM74700QDBVRQ1                       |TI          |C2941042   |IDEAL DIODE CONTROLLER|0,93          |1         |1     |0,93            |19,67           |https://www.lcsc.com/product-detail/C2941042.html  |
|LMR33630AQRNXRQ1                     |TI          |C1850374   |BUCK REGULATOR|0,63          |1         |1     |0,63            |13,39           |https://www.lcsc.com/product-detail/C1850374.html  |
|SIT3491EESD                          |SIT         |C496617    |RS-422 TRANSCEIVER|0,53          |1         |1     |0,53            |11,36           |https://www.lcsc.com/product-detail/C496617.html   |
|XR1040-220M                          |XR          |C5307652   |BUCK REGULATOR INDUCTOR|0,15          |5         |5     |0,75            |15,89           |https://www.lcsc.com/product-detail/C5307652.html  |
|WSD4066DN33                          |Winsok Semicon|C377861    |RCB MOSFET|0,32          |1         |2     |0,64            |13,51           |https://www.lcsc.com/product-detail/C377861.html   |
|PESD3V3L4UG                          |Nexperia    |C70500     |SWD TVS ARRAY|0,1           |5         |5     |0,48            |10,14           |https://www.lcsc.com/product-detail/C70500.html    |
|SM712-02HTG                          |Littelfuse  |C172881    |RS-422 TVS DIODE|0,41          |5         |1     |0,41            |8,79            |https://www.lcsc.com/product-detail/C172881.html   |
|SMF30CA                              |Littelfuse  |C3720992   |TVS DIODE (24V LINE)|0,14          |5         |5     |0,68            |14,35           |https://www.lcsc.com/product-detail/C3720992.html  |
|STM32G031K8U6                        |ST          |C432207    |MCU |1,99          |1         |1     |1,99            |42,31           |https://www.lcsc.com/product-detail/C432207.html   |
|TPS274C65ASHRHAR                     |TI          |C36619787  |POWER SWITCH|6,46          |1         |1     |6,46            |137,34          |https://www.lcsc.com/product-detail/C36619787 .html|
|XL-3216SURC                          |XINGLIGHT   |C965822    |RED LED (1206)|0,01          |50        |50    |0,51            |10,84           |https://www.lcsc.com/product-detail/C965822.html   |
|XL-3216SYGC                          |XINGLIGHT   |C965826    |GREEN LED (1206)|0,01          |50        |50    |0,59            |12,44           |https://www.lcsc.com/product-detail/C965826.html   |
|XL-1608UYC-06                        |XINGLIGHT   |C965802    |YELLOW LED (0603)|0,01          |100       |100   |0,75            |15,95           |https://www.lcsc.com/product-detail/C965802.html   |
|XL-1608SURC-06                       |XINGLIGHT   |C965799    |RED LED (0603)|0             |100       |100   |0,35            |7,44            |https://www.lcsc.com/product-detail/C965799.html   |
|F.0603.00025/P2-0603G1TS2-06T-002    |TUOZHAN     |C7496818   |GREEN LED (0603)|0             |100       |100   |0,41            |8,72            |https://www.lcsc.com/product-detail/C7496818.html  |
|GL0603UB01                           |Guiguang light|C51933294  |BLUE LED (0603)|0             |50        |50    |0,14            |2,98            |https://www.lcsc.com/product-detail/C51933294.html |
|JST B4B-XH-A(LF)(SN)                 |JST         |C144395    |JST XH MALE HEADER 4P|0,06          |10        |10    |0,61            |13,05           |https://www.lcsc.com/product-detail/C144395.html   |
|JST XHP-4                            |JST         |C144403    |JST XH FEMALE HOUSING 4P|0,02          |20        |20    |0,49            |10,33           |https://www.lcsc.com/product-detail/C144403.html   |
|JST SXH-001T-P0.6                    |JST         |C140573    |JST XH FEMALE CONTACT|0,01          |100       |100   |1,27            |27              |https://www.lcsc.com/product-detail/C140573.html   |
|RC01133                              |RCH         |C708616    |RJ45 CONNECTOR|0,21          |5         |5     |1,05            |22,28           |https://www.lcsc.com/product-detail/C708616.html   |
|SMQS-06R-TP                          |SM Switch   |C5299507   |6P SPST DIP SWITCH|0,26          |7         |7     |1,82            |38,74           |https://www.lcsc.com/product-detail/C5299507.html  |
|PZ127V-12-14-H10-0680                |XFCN        |C51889444  |14P HEADER|0,06          |10        |10    |0,63            |13,42           |https://www.lcsc.com/product-detail/C51889444.html |
|GT-TZ084B-H015-L1                    |G-Switch    |C29780122  |TACTILE SWITCH SMD|0,01          |40        |40    |0,28            |6,04            |https://www.lcsc.com/product-detail/C29780122.html |
|CGA0603X7R224K500JT                  |HRE         |C6119835   |220n|0,01          |50        |50    |0,49            |10,31           |https://www.lcsc.com/product-detail/C6119835.html  |
|RVT1H470M0607                        |Honor Elec  |C3349      |47u |0,04          |20        |20    |0,73            |15,43           |https://www.lcsc.com/product-detail/C3349.html     |
|GRM31CR71H475KA12L                   |muRata      |C77096     |4.7u|0,19          |5         |5     |0,97            |20,56           |https://www.lcsc.com/product-detail/C77096.html    |
|GCM188R71H104KA57J                   |muRata      |C3011652   |100n|0,01          |100       |100   |1,4             |29,76           |https://www.lcsc.com/product-detail/C3011652.html  |
|TCC0603X7R105K250CT                  |CCTC        |C380328    |1u  |0,02          |50        |50    |0,87            |18,5            |https://www.lcsc.com/product-detail/C380328.html   |
|GRM31CR60J107ME39L                   |muRata      |C77085     |100u|0,24          |5         |5     |1,22            |26,01           |https://www.lcsc.com/product-detail/C77085.html    |
|GRM21BR71C475KE51K                   |muRata      |C2203601   |4.7u|0,05          |10        |10    |0,5             |10,65           |https://www.lcsc.com/product-detail/C2203601.html  |
|TCC0603COG101J500CTM                 |CCTC        |C48543617  |100p|0,01          |100       |100   |0,53            |11,27           |https://www.lcsc.com/product-detail/C48543617.html |
|2F01MC105X3M9D0                      |GYZ         |C54824972  |1u  |0,01          |50        |50    |0,57            |12,12           |https://www.lcsc.com/product-detail/C54824972.html |
|RM2512FBR008GM                       |LIZ         |C5154825   |8m  |0,07          |10        |10    |0,66            |13,99           |https://www.lcsc.com/product-detail/C5154825.html  |
|1RC0603J0103                         |SAE         |C54531638  |10k |0             |100       |100   |0,18            |3,83            |https://www.lcsc.com/product-detail/C54531638.html |
|AC0603FR-7W4K7L                      |YAGEO       |C5936495   |4.7k|0,01          |100       |100   |0,6             |12,76           |https://www.lcsc.com/product-detail/C5936495.html  |
|CRCW0603100KFKEC                     |VISHAY      |C5369222   |100k|0             |100       |100   |0,31            |6,59            |https://www.lcsc.com/product-detail/C5369222.html  |
|CRCW060343K2FKEA                     |VISHAY      |C843954    |43.2k|0             |100       |100   |0,42            |8,93            |https://www.lcsc.com/product-detail/C843954.html   |
|FRC0603F82R0TS                       |FOJAN       |C2907073   |82R |0             |100       |100   |0,19            |4,04            |https://www.lcsc.com/product-detail/C2907073.html  |
|CRCW0603120RFKEA                     |VISHAY      |C844736    |120R|0             |100       |100   |0,47            |9,99            |https://www.lcsc.com/product-detail/C844736.html   |
|PCB                                  |JLCPCB      |N/A        |PCB |13,83         |1         |1     |13,83           |294,03          |                                                   |
|TOTAL COST:                          |            |           |    |              |          |      |51,58           |1096,56         |                                                   |



Combined with shipping, everything turns out to be about 55USD.
