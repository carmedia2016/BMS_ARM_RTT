注意事项：
1、CORTEX-M4、RT_Thread、BMS、DRV、SOXLib
以上文件夹中的文件都是多个工程共享的，所有文件不存储在项目所在主目录，而是在更上一层的BMS_Base_Code目录中。
2、文件结构
APP文件夹中的application.c为整个工程逻辑控制部分。
BMS文件夹中的是BMS部分代码
DRV文件夹中的代码是开发板的各个外设的驱动中间层部分
BSP文件夹中的代码是外设驱动中间层与底层驱动之间的接口
SOXLib文件夹中是SOXlib库，为二进制文件。


