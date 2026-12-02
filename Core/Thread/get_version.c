
#define GET_VERSION_C				1		//

#include "macro_definition.h"  // 包含版本号宏定义的头文件
#include <stdio.h>

int main() {
    FILE *fp = fopen("../Tools/version_info.txt", "w");
    // 直接输出宏计算后的实际值
    fprintf(fp, "VERSION_MAJOR=%d\n", VERSION_MAJOR);
    fprintf(fp, "VERSION_MINOR=%d\n", VERSION_MINOR);
    fprintf(fp, "VERSION_PATCH=%d\n", VERSION_PATCH);
    fclose(fp);
    return 0;
}



