//  ============  ESP32-S3_BLE_In[x] <--- Android_App_[x]   ============
============ Nodo 1 (Tablero de control), paquete 0  ============
BLE_In[000]   <---   [0]   NumPaquete (00)
BLE_In[001]   <---   [1]   NumNodo  (01)
BLE_In[002]   <---   [2]   
BLE_In[003]   <---   [3]   
BLE_In[004]   <---   [4]   
BLE_In[005]   <---   [5]   
BLE_In[006]   <---   [6]   TonFlujoBombaFrente
BLE_In[007]   <---   [7]   TonFlujoBombaFondo
BLE_In[008]   <---   [8]   TonFlujoBombaSuccion
BLE_In[009]   <---   [9]   nivelTfrenteSelection
BLE_In[010]   <---   [10]  nivelTfondoSelection
BLE_In[011]   <---   [11]  porcMaxTfrente
BLE_In[012]   <---   [12]  porcMinTfrente
BLE_In[013]   <---   [13]  porcMaxTfondo
BLE_In[014]   <---   [14]  porcMinTfondo
BLE_In[015]   <---   [15]  
BLE_In[016]   <---   [16]
BLE_In[017]   <---   [17]
BLE_In[018]   <---   [18]
BLE_In[019]   <---   [19]
BLE_In[020]   <---   [20]
BLE_In[021]   <---   [21]  Chips Auto/Man
posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...SwAutoManBombaFrente
[1] ...SwAutoManBombaFondo
[2] ...SwAutoManBombaCisterna
[3] ...
[4] ...
[5] ...
[6] ...
[7] ...
BLE_In[022]   <---   [22]  Chips Stop-Run y Valvula
posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...ParoBombaTfrente
[1] ...ArranqueBombaTfrente
[2] ...ParoBombaTfondo
[3] ...ArranqueBombaTfondo
[4] ...ParoBombaSuccion
[5] ...ArranqueBombaSuccion
[6] ...Evalvula
[7] ...
BLE_In[023]   <---   [23]
posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...SelSonicoPresionTfrente
[1] ...SelSonicoPresionTfondo
[2] ...SelSonicoPresionCisterna
[3] ...SelCalibMedirTfrente
[4] ...SelCalibMedirTfondo
[5] ...SelCalibMedirCisterna
[6] ...SelIntervaloHorario
[7] ...
BLE_In[024]   <---   [24]


posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...DomingoMañanaSiNo
[1] ...LunesMañanaSiNo
[2] ...MartesMañanaSiNo
[3] ...MiercolesMañanaSiNo
[4] ...JuevesMañanaSiNo
[5] ...ViernesMañanaSiNo
[6] ...SabadoMañanaSiNo
[7] ...
BLE_In[025]   <---   [25]   
posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...DomingoTardeSiNo
[1] ...LunesTardeSiNo
[2] ...MartesTardeSiNo
[3] ...MiercolesTardeSiNo
[4] ...JuevesTardeSiNo
[5] ...ViernesTardeSiNo
[6] ...SabadoTardeSiNo
[7] ...
BLE_In[026]   <---   [26]   DomingoMañana
BLE_In[027]   <---   [27]   DomingoMañana

============ Nodo 1 (Tablero de control), Paquete 1  ============
BLE_In[028]   <---   [28]   NumPaquete (01)
BLE_In[029]   <---   [29]   NumNodo  (01)
BLE_In[030]   <---   [30]   TimeLunesMañana
BLE_In[031]   <---   [31]   LunesMañana
BLE_In[032]   <---   [32]   MartesMañana
BLE_In[033]   <---   [33]   MartesMañana
BLE_In[034]   <---   [34]   MiercolesMañana
BLE_In[035]   <---   [35]   MiercolesMañana
BLE_In[036]   <---   [36]   JuevesMañana
BLE_In[037]   <---   [37]   JuevesMañana
BLE_In[038]   <---   [38]   ViernesMañana
BLE_In[039]   <---   [39]   ViernesMañana
BLE_In[040]   <---   [40]   SabadoMañana
BLE_In[041]   <---   [41]   SabadoMañana
BLE_In[042]   <---   [42]   DomingoTarde
BLE_In[043]   <---   [43]   DomingoTarde
BLE_In[044]   <---   [44]   LunesTarde
BLE_In[045]   <---   [45]   LunesTarde
BLE_In[046]   <---   [46]   MartesTarde
BLE_In[047]   <---   [47]   MartesTarde
BLE_In[048]   <---   [48]   MiercolesTarde
BLE_In[049]   <---   [49]   MiercolesTarde
BLE_In[050]   <---   [50]   JuevesTarde
BLE_In[051]   <---   [51]   JuevesTarde
BLE_In[052]   <---   [52]   ViernesTarde
BLE_In[053]   <---   [53]   ViernesTarde
BLE_In[054]   <---   [54]   SabadoTarde
BLE_In[055]   <---   [55]   SabadoTarde

============ Nodo 2 (Tinaco Fondo), Paquete 0 (unico)  ============
BLE_In[056]   <---   [56]   NumPaquete (00)
BLE_In[057]   <---   [57]   NumNodo  (02)
BLE_In[058]   <---   [58]   Sonico/Presion Medir y Calibrar
posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...chipSelSensorCisterna  x
[1] ...chipSelSensorTfrente   x
[2] ...chipSelSensorTfondo
[3] ...chipCalMedCisterna     x
[4] ...chipCalMedTfrente      x
[5] ...chipCalMedTfondo
[6] ...bombeoReposoBFrente    x
[7] ...bombeoReposoBFondo     
BLE_In[059]   <---   [59]   ...
BLE_In[060]   <---   [60]   calibrarRunPresionMode
BLE_In[061]   <---   [61]   ...
BLE_In[062]   <---   [62]   calibrarRunSonicoMode
BLE_In[063]   <---   [63]   ...
BLE_In[064]   <---   [64]   pwmActiveTimeBombeo
BLE_In[065]   <---   [65]   pwmInactiveTimeBombeo
BLE_In[066]   <---   [66]   pwmActiveTimeMonitor
BLE_In[067]   <---   [67]   pwmInactiveTimeMonitor
BLE_In[068]   <---   [68]
BLE_In[069]   <---   [69]
BLE_In[070]   <---   [70]
BLE_In[071]   <---   [71]
BLE_In[072]   <---   [72]
BLE_In[073]   <---   [73]
BLE_In[074]   <---   [74]
BLE_In[075]   <---   [75]
BLE_In[076]   <---   [76]
BLE_In[077]   <---   [77]
BLE_In[078]   <---   [78]
BLE_In[079]   <---   [79]
BLE_In[080]   <---   [80]
BLE_In[081]   <---   [81]
BLE_In[082]   <---   [82]
BLE_In[083]   <---   [83]

============ Nodo 3 (Tinaco Frente), Paquete 0 (unico)  ============
BLE_In[084]   <---   [84]   NumPaquete (00)
BLE_In[085]   <---   [85]   NumNodo  (03)
BLE_In[086]   <---   [86]   selectores Sonico/Presion y  Medir/Calibrar
posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...chipSelSensorCisterna
[1] ...chipCalSensorCisterna
[2] ...
[3] ...
[4] ...
[5] ...
[6] ...
[7] ...
BLE_In[087]   <---   [87]   ...
BLE_In[088]   <---   [88]   calibrarRunPresionMode
BLE_In[089]   <---   [89]   ...
BLE_In[090]   <---   [90]   calibrarRunSonicoMode
BLE_In[091]   <---   [91]   ...
BLE_In[092]   <---   [92]   pwmActiveTimeBombeo
BLE_In[093]   <---   [93]   pwmInactiveTimeBombeo
BLE_In[094]   <---   [94]   pwmActiveTimeMonitor
BLE_In[095]   <---   [95]   pwmInactiveTimeMonitor
BLE_In[096]   <---   [96]
BLE_In[097]   <---   [97]
BLE_In[098]   <---   [98]
BLE_In[099]   <---   [99]
BLE_In[100]   <---   [100]
BLE_In[101]   <---   [101]
BLE_In[102]   <---   [102]
BLE_In[103]   <---   [103]
BLE_In[104]   <---   [104]
BLE_In[105]   <---   [105]
BLE_In[106]   <---   [106]
BLE_In[107]   <---   [107]
BLE_In[108]   <---   [108]
BLE_In[109]   <---   [109]
BLE_In[110]   <---   [110]
BLE_In[111]   <---   [111]

============ Nodo 4 (Cisterna), Paquete 0 (unico)  ============
BLE_In[112]   <---   [112]   NumPaquete (00)  
BLE_In[113]   <---   [113]   NumNodo  (04)
BLE_In[114]   <---   [114]   selectores Sonico/Presion y  Medir/Calibrar
posiciones bit  [7 6 5 4 3 2 1 0]
[0] ...chipSelSensorCisterna
[1] ...chipSelSensorTfrente    x
[2] ...chipSelSensorTfondo     x
[3] ...chipCalMedCisterna
[4] ...chipCalMedTfrente       x
[5] ...chipCalMedTfondo        x
[6] ...bombeoReposoBFrente
[7] ...bombeoReposoBFondo
BLE_In[115]   <---   [115]   
BLE_In[116]   <---   [116]   
BLE_In[117]   <---   [117]  
BLE_In[118]   <---   [118]   
BLE_In[119]   <---   [119]   
BLE_In[120]   <---   [120]   pwmActiveTimeBombeo
BLE_In[121]   <---   [121]   pwmInactiveTimeBombeo
BLE_In[122]   <---   [122]   pwmActiveTimeMonitor
BLE_In[123]   <---   [123]   pwmInactiveTimeMonitor
BLE_In[124]   <---   [124]
BLE_In[125]   <---   [125]
BLE_In[126]   <---   [126]
BLE_In[127]   <---   [127]
BLE_In[128]   <---   [128]
BLE_In[129]   <---   [129]
BLE_In[130]   <---   [130]
BLE_In[131]   <---   [131]
BLE_In[132]   <---   [132]
BLE_In[133]   <---   [133]
BLE_In[134]   <---   [134]
BLE_In[135]   <---   [135]
BLE_In[136]   <---   [136]
BLE_In[137]   <---   [137]
BLE_In[138]   <---   [138]
BLE_In[139]   <---   [139]
