//------------------------------- Modbus data ----------------------------------------------------//
---------------------------------- E <--- M -------------------------------------------------------
holdingRegisters[0]  = selSonicoPresion               0 = Sonico, 1 = Presion

holdingRegisters[1]  = calibrarRunPresionMode         0 = Run,    1 = Calibrar   
holdingRegisters[2]  = calibrarRunSonicoMode          0 = Run,    1 = Calibrar
holdingRegisters[3]  = pwmActiveTime
holdingRegisters[4]  = pwmInactiveTime
holdingRegisters[5]  = 
holdingRegisters[6]  = 
holdingRegisters[7]  = 
holdingRegisters[8]  =
holdingRegisters[9]  =
holdingRegisters[10] =
holdingRegisters[11] =
holdingRegisters[12] =

---------------------------------- E ---> M -------------------------------------------------------
inputRegisters[0] =    --- PCF8574_P0--A0  pwm1MonDin        [pos_0]       W TaskReadDins()     |   
                       --- PCF8574_P1--A1  pwm2MonDin        [pos_1]       W TaskReadDins()     |
                       --- PCF8574_P2--A2  nivelBajoDin      [pos_2]       W TaskReadDins()     |
                       --- PCF8574_P3--A3  nivelMedioDin     [pos_3]       W TaskReadDins()     |
                       --- PCF8574_P7--A4  nivelAltoDin      [pos_4]       W TaskReadDins()     |
                       --- PCF8574_P6--A5  flujoDin          [pos_5]       W TaskReadDins()     |
                       --- PCF8574_P5--A6                    [pos_6]       W TaskReadDins()     |
                       --- PCF8574_P4--A7                    [pos_7]       W TaskReadDins()     |

                       --- maxSonicoCalibrated               [pos_8]                            |
                       --- minSonicoCalibrated               [pos_9]                            |
                       --- calibradoSonico                   [pos_10]      W NivelSonico()      |
                       --- med0_cal1_Sonico                  [pos_11]      W NivelSonico()      |
                       --- maxPresionCalibrated              [pos_12]      W NivelSonico()      |
                       --- minPresionCalibrated              [pos_13]      W NivelSonico()      |
                       --- calibradoPresion                  [pos_14]      W NivelPresion()     |
                       --- med0_cal1_Presion                 [pos_15]      W NivelPresion()     |
                                                                                                |
inputRegisters[1] =    --- senSonicoDetectado                [pos_0]       W NivelPresion()     |
                       --- senPresionDetectado               [pos_1]       W NivelPresion()     |
                       --- detectadoMsd                      [pos_2]                            |
                       --- A8?                               [pos_3]                            |
                       --- A9?                               [pos_4]                            |
                       ---                                   [pos_5]                            |
                       ---                                   [pos_6]                            |
                       ---                                   [pos_7]                            |

                       ---                                   [pos_8]                            |
                       ---                                   [pos_9]                            |
                       ---                                   [pos_10]                           |
                       ---                                   [pos_11]                           |
                       ---                                   [pos_12]                           |
                       ---                                   [pos_13]                           |
                       ---                        [pos_14]                           |                
                       ---                                   [pos_15]                           |
                       
inputRegisters[2] =    --- nivelSonicoFiltrado                             W NivelSonico()      |
inputRegisters[3] =    --- nivelPresionFiltrado                            W NivelPresion()     |
inputRegisters[4] =    --- tempPcb                                                              |
inputRegisters[5] =    ---   ...                                                                |
inputRegisters[6] =    ---   ...                                                                |
inputRegisters[7] =    ---   ...                                                                |
inputRegisters[8] =    ---   ...                                                                |
inputRegisters[9] =    ---   ...                                                                |
inputRegisters[10] =   ---   ...                                                                |
inputRegisters[11] =   ---   ...                                                                |
inputRegisters[12] =   ---   ...                                                                |


































// ------------------------------------------------------------------------------------------------|
// holdingRegisters[0]    --- selSonicoPresion          [pos_0]               R TaskModbusRtu()    | E <--- M
//                        --- calibrarPresionMode       [pos_1]               R TaskModbusRtu()    |
//                        --- calibrarSonicMode         [pos_2]               R TaskModbusRtu()    |
//                        ---    ...                      ...                                      |
//                        ---    ...                      ...                                      |
//                        ---    ...                    [pos_15]                                   |
//                                                                                                 |
// holdingRegisters[1]    --- pwmActiveTime                                   R TaskModbusRtu()    |
// holdingRegisters[2]    --- pwmInactiveTime                                 R TaskModbusRtu()    |
// holdingRegisters[3]    ---    ...                                                               |
// holdingRegisters[4]    ---    ...                                                               |
// holdingRegisters[5]    ---    ...                                                               |
// holdingRegisters[6]    ---    ...                                                               |
// holdingRegisters[7]    ---    ...                                                               |
// holdingRegisters[8]    ---    ...                                                               |
// holdingRegisters[9]    ---    ...                                                               |
// holdingRegisters[10]   ---    ...                                                               |
// holdingRegisters[11]   ---    ...                                                               |
// holdingRegisters[12]   ---    ...                                                               |
// ------------------------------------------------------------------------------------------------|
// inputRegisters[0]      --- PCF8574_P0--A1  pwm1MonDin        [pos_0]       W TaskReadDins()     |   E ---> M
//                        --- PCF8574_P1--A2  pwm2MonDin        [pos_1]       W TaskReadDins()     |
//                        --- PCF8574_P2--A3  nivelMinDin       [pos_2]       W TaskReadDins()     |
//                        --- PCF8574_P3--A4  nivelMedioDin     [pos_3]       W TaskReadDins()     |
//                        --- PCF8574_P7--A5  ...               [pos_4]       W TaskReadDins()     |
//                        --- PCF8574_P6--A6  ...               [pos_5]       W TaskReadDins()     |
//                        --- PCF8574_P5--A7  flujoDin          [pos_6]       W TaskReadDins()     |
//                        --- PCF8574_P4--A8  nivelMaxDin       [pos_7]       W TaskReadDins()     |
//                        --- ESP32_D02--A9   ...               [pos_8]                            |
//                        --- ESP32_D04--A10  ...               [pos_9]                            |
//                        --- maxSonicoCalibrated               [pos_10]      W NivelSonico()      |
//                        --- minSonicoCalibrated               [pos_11]      W NivelSonico()      |
//                        --- calibradoSonico                   [pos_12]      W NivelSonico()      |
//                        --- calibrarSonicoMode                [pos_13]      W NivelSonico()      |
//                        --- maxPresionCalibrated              [pos_14]      W NivelPresion()     |
//                        --- minPresionCalibrated              [pos_15]      W NivelPresion()     |
//                                                                                                 |
// inputRegisters[1]      --- calibradoPresion                  [pos_0]       W NivelPresion()     |
//                        --- calibrarPresionMode               [pos_1]       W NivelPresion()     |
//                        --- detectadoMsd                      [pos_02                            |
//                        ---   ...                              ...                               |
//                        ---   ...                              ...                               |
//                        ---   ...                             [pos_15]                           |
//                                                                                                 |
// inputRegisters[2]      --- nivelSonicoEscalado                             W NivelSonico()      |
// inputRegisters[3]      --- nivelPresionEscalado                            W NivelPresion()     |
// inputRegisters[4]      --- tempPcb                                                              |
// inputRegisters[5]      ---   ...                                                                |
// inputRegisters[6]      ---   ...                                                                |
// inputRegisters[7]      ---   ...                                                                |
// inputRegisters[8]      ---   ...                                                                |
// inputRegisters[9]      ---   ...                                                                |
// inputRegisters[10]     ---   ...                                                                |
// inputRegisters[11]     ---   ...                                                                |
// inputRegisters[12]     ---   ...                                                                |
// ------------------------------------------------------------------------------------------------|