
// 基于神佑小源内存工具开发
// c语言只花了几天过一遍基础，语法不是那么熟练
// 只写了ca内存d类型
// 我的取值范围是从地址开始划分512，判断每个范围内是否有这些值
// gg的联合搜索区间判断应该和我的不一样
// 要修改成gg那种也是可行的
// 这只是练手demo，没有什么难度，仅做参考

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <fcntl.h>
#include <vector>
#include <pthread.h>
#include <unistd.h>


//内存范围
#define RANGE_ALL 0                       //以下所有内存
#define RANGE_JAVA_HEAP 1              //Jh内存
#define RANGE_C_HEAP 2                  //Ch内存 
#define RANGE_C_ALLOC 3                 //Ca内存
#define RANGE_C_DATA 4                  //Cd内存
#define RANGE_C_BSS 5                    //Cb内存
#define RANGE_ANONYMOUS 7            //A内存
#define RANGE_JAVA 8                    //J内存
#define RANGE_STACK 9                  //S内存
#define RANGE_ASHMEM 10              //As内存
#define RANGE_VIDEO 11                 //V内存
#define RANGE_BAD 13                   //B内存
#define RANGE_CODE_APP 14            //Xa内存
#define RANGE_CODE_SYSTEM 15       //Xs内存

//搜索类型
#define TYPE_DWORD 1          //D类型
#define TYPE_FLOAT 2           //F类型
#define TYPE_DOUBLE 3         //E类型
#define TYPE_WORD 4           //W类型
#define TYPE_BYTE 5            //B类型
#define TYPE_QWORD 6         //Q类型
#define UNION_DWORD 7        //联合搜索D类型

//类型字符号
#define DWORD int
#define FLOAT float
#define DOUBLE double
#define WORD short
#define BYTE char
#define QWORD long


struct Data {
	int pid;
	int range;
} data;


static bool freeze;


struct Table {
	char *value;
	unsigned long addr;
	int type;
};


using namespace std;

vector <unsigned long> sresult;
vector <unsigned long> oresult;
vector <Table> item;
vector <unsigned long> uresult;//联合数值集合
vector <unsigned long> unionresult;//联合范围内的集合
vector <unsigned long> splitresult;//分割字符串集合
vector <unsigned long> conformDataResult;//符合条件的联合搜索结果集
vector <unsigned long> filterresult;//过滤的结果集

int BMPid(char *name);//获取包名pid
void BM(char *name);//设置包名
void NC(int range);//设置内存范围
unsigned long JZ(char *name);//获取基址


void SS(char *value, int type);//内存搜索
void SSDword(int fd, DWORD value, unsigned long addr, int size);//内存搜索D类型
void SSFloat(int fd, FLOAT value, unsigned long addr, int size);//内存搜索F类型
void SSDouble(int fd, DOUBLE value, unsigned long addr, int size);//内存搜索E类型”
void SSWord(int fd, WORD value, unsigned long addr, int size);//内存搜索W类型
void SSByte(int fd, BYTE value, unsigned long addr, int size);//内存搜索B类型
void SSQword(int fd, QWORD value, unsigned long addr, int size);//内存搜索Q类型
void UNIONSSDword(int fd, char *value, unsigned long addr, int size);//内存联合搜索D类型

void PY(char *value, int type, unsigned long offset);//内存偏移搜索
void PYDword(int fd,  int value, unsigned long offset);//内存偏移搜索D类型
void PYFloat(int fd, float value, unsigned long offset);//内存偏移搜索F类型
void PYDouble(int fd, double value, unsigned long offset);//内存偏移搜索E类型
void PYWord(int fd,  short value, unsigned long offset);//内存偏移搜索W类型
void PYByte(int fd,  char value, unsigned long offset);//内存偏移搜索B类型
void PYQword(int fd,  long value, unsigned long offset);//内存偏移搜索Q类型

void XG(char *value, int type, unsigned long offset);//内存写入
void XGDword(int fd, int value, unsigned long offset);//内存写入D类型
void XGFloat(int fd, float value, unsigned long offset);//内存写入F类型
void XGDouble(int fd, double value, unsigned long offset);//内存写入E类型
void XGWord(int fd, short value, unsigned long offset);//内存写入W类型
void XGByte(int fd, char value, unsigned long offset);//内存写入B类型
void XGQword(int fd, long value, unsigned long offset);//内存写入Q类型

//过滤联合数值
void FilterDword(int fd,  int value);
//修改联合数值
void XGFilterDword(int fd,  int value);

void setValue(char *value, unsigned long addr, int type);//设置数值
void setValueDword(int fd, int value, unsigned long addr);//设置D类型数值
void setValueFloat(int fd, float value, unsigned long addr);//设置F类型数值
void setValueDouble(int fd, double value, unsigned long addr);//设置E类型数值
void setValueWord(int fd, short value, unsigned long addr);//设置W类型数值
void setValueByte(int fd, char value, unsigned long addr);//设置B类型数值
void setValueQword(int fd, long value, unsigned long addr);//设置Q类型数值

DWORD readDword(unsigned long);//读取D类型数值
FLOAT readFloat(unsigned long);//读取F类型数值
DOUBLE readDouble(unsigned long);//读取E类型数值
WORD readWord(unsigned long);//读取W类型数值
BYTE readByte(unsigned long);//读取B类型数值
QWORD readQword(unsigned long);//读取Q类型数值
unsigned long readLong(unsigned long);//读取指针
void QK();//清空搜索结果
void BH();//绕过游戏保护
int SL();//获取搜索结果数量
unsigned long *getResult(int count);//获取搜索结果地址
void *thread(void *arg);//冻结线程
void addListItem(char *value, unsigned long addr, int type);//添加一个项目
void removeListItem(unsigned long addr);//移除一个项目
void startFreeze();//启动冻结线程
void stopFreeze();//关闭冻结线程


int BMPid(char *name) {
	int pid = -1;
	char cmdline[1024];
	char cmdname[1024];
	DIR *dir = opendir("/proc");
	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL) {
	int id = atoi(entry->d_name);
	if (id != 0) {
	snprintf(cmdline, sizeof(cmdline), "/proc/%d/cmdline", id);
	FILE *fp = fopen(cmdline, "r");
	if (fp != NULL) {
	fgets(cmdname, sizeof(cmdname), fp);
	fclose(fp);
	if (strcmp(cmdname, name) == 0) {
	pid = id;
	break;
	}
	}
	}
	}
	closedir(dir);
	return pid;
}


void BM(char *name) {
	data.pid = BMPid(name);
	printf("神佑小源内存工具\n");
}
    

void NC(int range) {
	data.range = range;
}


void BH()
{
	system("echo 0 > /proc/sys/fs/inotify/max_user_watches");
	//char ml[80];
	//sprintf(ml,"chmod 444 /data/data/%s/files",bm);
	//system(ml);
}


unsigned long JZ(char *module) {
	char mapPath[1024];
	char mapLine[1024];
	unsigned long addr;
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, module)) {
	addr = strtoul(mapLine, NULL, 16);
	break;
	}
	}
	}
	fclose(fp);
	return addr;
}



void range_all(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") || strstr(mapLine, "r-xp")){
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}

void range_java_heap(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "/dev/ashmem/")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	} 
	}
	}
	}
	}
}


void range_c_heap(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "[heap]")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}	
	}
	}
	}
	}
}


void range_c_alloc(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "[anon:libc_malloc]")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;	
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
    case UNION_DWORD:
	UNIONSSDword(fd, value, start, size);
	break;	
	}
	}
	}
	}
	}
}
		
void range_c_data(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "/data/app/")){
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;	
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}

void range_c_bss(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "[anon:.bss]")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	} 
	}
	}
	}
	}
}

void range_java(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "dalvik-CompilerMetadata") || strstr(mapLine, "dalvik-LinearAlloc") ||
   	   strstr(mapLine, "dalvik-indirect") || strstr(mapLine, "dalvik-rosalloc") ||
   	   strstr(mapLine, "dalvik-card") || strstr(mapLine, "dalvik-mark") ||
   	   strstr(mapLine, "dalvik-") && strstr(mapLine, "space"))
	{
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;	
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}

void range_anonymous(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	char module[256];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw")) {
	memset(module, 0, sizeof(module));
	sscanf(mapLine, "%lx-%lx %*s %*lx %*s %*d%s", &start, &end, &module);
	if (strcmp(module, "") == 0) {
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;	
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
    }
}

void range_stack(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "[stack]")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}

void range_ashmem(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "/dev/ashmem/") && !strstr(mapLine, "dalvik")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}


void range_video(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "rw") && strstr(mapLine, "/dev/kgsl-3d0")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;	
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}


void range_bad(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "/system/fonts/")) {
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;	
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}


void range_code_app(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, "r-xp")  && strstr(mapLine, "/data/")){
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}	
	}
	}
	}
	}
}

void range_code_system(char *value, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	char mapPath[1024];
	sprintf(mapPath, "/proc/%d/maps", data.pid);
	FILE *fp = fopen(mapPath, "r");
	if (fp) {
	char mapLine[1024];
	unsigned long start;
	unsigned long end;
	while (fgets(mapLine, sizeof(mapLine), fp)) {
	if (strstr(mapLine, ".so")){
	sscanf(mapLine, "%lx-%lx", &start, &end);
	int size = end - start;
	switch (type) {
	case TYPE_DWORD:
	SSDword(fd, atoi(value), start, size);
	break;
	case TYPE_FLOAT:
	SSFloat(fd, atof(value), start, size);
	break;
	case TYPE_DOUBLE:
	SSDouble(fd, atof(value), start, size);
	break;
	case TYPE_WORD:
	SSWord(fd, atoi(value), start, size);
	break;	
	case TYPE_BYTE:
	SSByte(fd, atoi(value), start, size);
	break;	
	case TYPE_QWORD:
	SSQword(fd, atoi(value), start, size);
	break;	
	}
	}
	}
	}
	}
}

void SS(char *value, int type) {
	switch (data.range) {
	break;
	case RANGE_ALL:
	range_all(value, type);	
	break;
	case RANGE_JAVA_HEAP:
	range_java_heap(value, type);	
	break;
	case RANGE_C_HEAP:
	range_c_heap(value, type);
	break;
	case RANGE_C_ALLOC:
	range_c_alloc(value, type);
	break;
	case RANGE_C_DATA:
	range_c_data(value, type);
	break;
	case RANGE_C_BSS:
	range_c_bss(value, type);	
	break;
	case RANGE_JAVA:
	range_java(value, type);	
	break;		
	case RANGE_ANONYMOUS:
	range_anonymous(value, type);
	break;
	case RANGE_STACK:
	range_stack(value, type);	
	break;
	case RANGE_ASHMEM:
	range_ashmem(value, type);	
	break;
	case RANGE_VIDEO:
	range_video(value, type);
	break;	
	case RANGE_BAD:
	range_bad(value, type);
	break;		
	case RANGE_CODE_APP:
	range_code_app(value, type);
	break;	
	case RANGE_CODE_SYSTEM:
	range_code_system(value, type);
	break;		
		}	
}

void SSDword(int fd, DWORD value, unsigned long addr, int size) {
	void *buf = (void *) malloc(size);
	int ret = pread64(fd, buf, size, addr);
	if (ret == size) {
	int index = 0;
	
	while (index < size) {

	if (*(DWORD *) (buf + index) == value) {

	sresult.push_back(addr + index);
	}
	index += sizeof(DWORD);
	}
	}
	free(buf);
}

bool comp(int x ,int y)
{
    return x < y;
}

void UNIONSSDword(int fd, char *value, unsigned long addr, int size)
{
	char unionData[200];
    strcpy(unionData, value);
    // 分割字符串
    const char s[2] = ";";
    char *token;
    // 分割遍历
    token = strtok(unionData, s);
    while (token != NULL) {        
        //存入集合
        splitresult.push_back(atoi(token));
        token = strtok(NULL, s);
    }
    // 读取内存
    void *buf = (void *)malloc(size);
    int ret = pread64(fd, buf, size, addr);
    // 开辟内存空间
    int dSize = sizeof(DWORD);
    void *dBuf = (void *)malloc(dSize);
    if (ret == size) {
        // 遍历联合数值
        int index = 0;
        int sizeIndex = 512;
        // 默认范围512
        while (sizeIndex < size)	{
            while (index < sizeIndex)	{
                for (int i = 0;i < splitresult.size(); i++)	{
                    // 遍历地址
                    if (*(DWORD *) (buf + index) == splitresult[i])	{
                        uresult.push_back(addr + index);
                        unionresult.push_back(splitresult[i]);
                        printf("联合数值1=%d\n", *(DWORD *) (buf + index));
                    }
                }
                index += sizeof(DWORD);
            }
            // 遍历集合判断是否在区间
            sort(unionresult.begin(),unionresult.end(),comp);
            int num=0;
            for (int i = 0;i < unionresult.size(); i++)	{
              if(unionresult[i] != unionresult[i+1]){
                num++;
                
                if(num == splitresult.size()){
                  for (int i = 0;i < uresult.size(); i++)	{
                    filterresult.push_back(uresult[i]);
                  }
                }
              }
            }
            uresult.clear();
            unionresult.clear();
            sizeIndex += 512;
        }
        while (index < size) {
            // 遍历地址
            for (int i = 0;i < splitresult.size();i++)	{
                if (*(DWORD *) (buf + index) == splitresult[i])	{
                    uresult.push_back(addr + index);
                    unionresult.push_back(splitresult[i]);
                    printf("联合数值2=%d\n", *(DWORD *) (buf + index));
                }
            }
            index += sizeof(DWORD);
        }
        // 遍历集合判断是否在区间
            sort(unionresult.begin(),unionresult.end(),comp);
            int num=0;
            for (int i = 0;i < unionresult.size(); i++)	{
              if(unionresult[i]!=unionresult[i+1]){
                num++;
                
                if(num == splitresult.size()){
                  for (int i = 0;i < uresult.size(); i++)	{
                    filterresult.push_back(uresult[i]);
                    
                  }
                }
              }
            }
            uresult.clear();
            unionresult.clear();
    }
    splitresult.clear();
    free(buf);
    free(dBuf);
}
//过滤
void FilterDword(int fd,DWORD value) {
	int size = sizeof(DWORD);
	void *buf = (void *) malloc(size);
	//oresult.clear();
	for (int i = 0; i < filterresult.size(); i++) {
	int ret = pread64(fd, buf, size, filterresult[i]);
	if (ret == size) {
	if (*(DWORD *) buf == value) {
	conformDataResult.push_back(filterresult[i]);
	}
	}
	}
	filterresult.clear();
	for (int i = 0; i < conformDataResult.size(); i++) {
	printf("conform=%d\n",conformDataResult[i]);
	}
	free(buf);
	
}

//修改
void XGFilterDword(int fd, DWORD value) {
	for (int i = 0; i < conformDataResult.size(); i++) {
	pwrite64(fd, &value, sizeof(DWORD), conformDataResult[i]);
	}
}


void SSFloat(int fd, FLOAT value, unsigned long addr, int size) {
	void *buf = (void *) malloc(size);
	int ret = pread64(fd, buf, size, addr);
	if (ret == size) {
	int index = 0;
	while (index < size) {
	if (*(FLOAT *) (buf + index) == value) {
	sresult.push_back(addr + index);
	}
	index += sizeof(FLOAT);
	}
	}
	free(buf);
}


void SSDouble(int fd, DOUBLE value, unsigned long addr, int size) {
	void *buf = (void *) malloc(size);
	int ret = pread64(fd, buf, size, addr);
	if (ret == size) {
	int index = 0;
	while (index < size) {
	if (*(DOUBLE *) (buf + index) == value) {
	sresult.push_back(addr + index);
	}
	index += sizeof(DOUBLE);
	}
	}
	free(buf);
}

void SSWord(int fd, WORD value, unsigned long addr, int size) {
	void *buf = (void *) malloc(size);
	int ret = pread64(fd, buf, size, addr);
	if (ret == size) {
	int index = 0;
	while (index < size) {
	if (*(WORD *) (buf + index) == value) {
	sresult.push_back(addr + index);
	}
	index += sizeof(WORD);
	}
	}
	free(buf);
}

void SSByte(int fd, BYTE value, unsigned long addr, int size) {
	void *buf = (void *) malloc(size);
	int ret = pread64(fd, buf, size, addr);
	if (ret == size) {
	int index = 0;
	while (index < size) {
	if (*(BYTE *) (buf + index) == value) {
	sresult.push_back(addr + index);
	}
	index += sizeof(BYTE);
	}
	}
	free(buf);
}

void SSQword(int fd, QWORD value, unsigned long addr, int size) {
	void *buf = (void *) malloc(size);
	int ret = pread64(fd, buf, size, addr);
	if (ret == size) {
	int index = 0;
	while (index < size) {
	if (*(QWORD *) (buf + index) == value) {
	sresult.push_back(addr + index);
	}
	index += sizeof(QWORD);
	}
	}
	free(buf);
}

void PY(char *value, int type, unsigned long offset) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	switch (type) {
	case TYPE_DWORD:
	PYDword(fd, atoi(value), offset);
	break;	
	case TYPE_FLOAT:
	PYFloat(fd, atof(value), offset);
	break;
	case TYPE_DOUBLE:
	PYDouble(fd, atof(value), offset);
	break;
	case TYPE_WORD:
	PYWord(fd, atoi(value), offset);
	break;	
	case TYPE_BYTE:
	PYByte(fd, atoi(value), offset);
	break;	
	case TYPE_QWORD:
	PYQword(fd, atoi(value), offset);
	break;	
	case UNION_DWORD:
	FilterDword(fd, atoi(value));
	break;	
	}
	}
	close(fd);
}


void PYDword(int fd, DWORD value, unsigned long offset) {
	int size = sizeof(DWORD);
	void *buf = (void *) malloc(size);
	oresult.clear();
	for (int i = 0; i < sresult.size(); i++) {
	int ret = pread64(fd, buf, size, sresult[i] + offset);
	if (ret == size) {
	if (*(DWORD *) buf == value) {
	oresult.push_back(sresult[i]);
	}
	}
	}
	sresult.clear();
	for (int i = 0; i < oresult.size(); i++) {
	sresult.push_back(oresult[i]);
	}
	free(buf);
}

void PYFloat(int fd, FLOAT value, unsigned long offset) {
	int size = sizeof(FLOAT);
	void *buf = (void *) malloc(size);
	oresult.clear();
	for (int i = 0; i < sresult.size(); i++) {
	int ret = pread64(fd, buf, size, sresult[i] + offset);
	if (ret == size) {
	if (*(FLOAT *) buf == value) {
	oresult.push_back(sresult[i]);
	}
	}
	}
	sresult.clear();
	for (int i = 0; i < oresult.size(); i++) {
	sresult.push_back(oresult[i]);
	}
	free(buf);
}


void PYDouble(int fd, DOUBLE value, unsigned long offset) {
	int size = sizeof(DOUBLE);
	void *buf = (void *) malloc(size);
	oresult.clear();
	for (int i = 0; i < sresult.size(); i++) {
	int ret = pread64(fd, buf, size, sresult[i] + offset);
	if (ret == size) {
	if (*(DOUBLE *) buf == value) {
	oresult.push_back(sresult[i]);
	}
	}
	}
	sresult.clear();
	for (int i = 0; i < oresult.size(); i++) {
	sresult.push_back(oresult[i]);
	}
	free(buf);
}

void PYWord(int fd, WORD value, unsigned long offset) {
	int size = sizeof(WORD);
	void *buf = (void *) malloc(size);
	oresult.clear();
	for (int i = 0; i < sresult.size(); i++) {
	int ret = pread64(fd, buf, size, sresult[i] + offset);
	if (ret == size) {
	if (*(WORD *) buf == value) {
	oresult.push_back(sresult[i]);
	}
	}
	}
	sresult.clear();
	for (int i = 0; i < oresult.size(); i++) {
	sresult.push_back(oresult[i]);
	}
	free(buf);
}

void PYByte(int fd, BYTE value, unsigned long offset) {
	int size = sizeof(BYTE);
	void *buf = (void *) malloc(size);
	oresult.clear();
	for (int i = 0; i < sresult.size(); i++) {
	int ret = pread64(fd, buf, size, sresult[i] + offset);
	if (ret == size) {
	if (*(BYTE *) buf == value) {
	oresult.push_back(sresult[i]);
	}
	}
	}
	sresult.clear();
	for (int i = 0; i < oresult.size(); i++) {
	sresult.push_back(oresult[i]);
	}
	free(buf);
}

void PYQword(int fd, QWORD value, unsigned long offset) {
	int size = sizeof(QWORD);
	void *buf = (void *) malloc(size);
	oresult.clear();
	for (int i = 0; i < sresult.size(); i++) {
	int ret = pread64(fd, buf, size, sresult[i] + offset);
	if (ret == size) {
	if (*(QWORD *) buf == value) {
	oresult.push_back(sresult[i]);
	}
	}
	}
	sresult.clear();
	for (int i = 0; i < oresult.size(); i++) {
	sresult.push_back(oresult[i]);
	}
	free(buf);
}

void XG(char *value, int type, unsigned long offset) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_WRONLY);
	if (fd != -1) {
	switch (type) {
	case TYPE_DWORD:
	XGDword(fd, atoi(value), offset);
	break;	
	case TYPE_FLOAT:
	XGFloat(fd, atof(value), offset);
	break;
	case TYPE_DOUBLE:
	XGDouble(fd, atof(value), offset);
	break;
	case TYPE_WORD:
	XGWord(fd, atoi(value), offset);
	break;	
	case TYPE_BYTE:
	XGByte(fd, atoi(value), offset);
	break;	
	case TYPE_QWORD:
	XGQword(fd, atoi(value), offset);
	break;	
	case UNION_DWORD:
	XGFilterDword(fd, atoi(value));
	break;	
	}
	}
	close(fd);
}


void XGDword(int fd, DWORD value, unsigned long offset) {
	for (int i = 0; i < sresult.size(); i++) {
	pwrite64(fd, &value, sizeof(DWORD), sresult[i] + offset);
	}
}

void XGFloat(int fd, FLOAT value, unsigned long offset) {
	for (int i = 0; i < sresult.size(); i++) {
	pwrite64(fd, &value, sizeof(FLOAT), sresult[i] + offset);
	}
}

void XGDouble(int fd, DOUBLE value, unsigned long offset) {
	for (int i = 0; i < sresult.size(); i++) {
	pwrite64(fd, &value, sizeof(DOUBLE), sresult[i] + offset);
	}
}

void XGWord(int fd, WORD value, unsigned long offset) {
	for (int i = 0; i < sresult.size(); i++) {
	pwrite64(fd, &value, sizeof(WORD), sresult[i] + offset);
	}
}

void XGByte(int fd, BYTE value, unsigned long offset) {
	for (int i = 0; i < sresult.size(); i++) {
	pwrite64(fd, &value, sizeof(BYTE), sresult[i] + offset);
	}
}

void XGQword(int fd, QWORD value, unsigned long offset) {
	for (int i = 0; i < sresult.size(); i++) {
	pwrite64(fd, &value, sizeof(QWORD), sresult[i] + offset);
	}
}

void setValue(char *value, unsigned long addr, int type) {
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_WRONLY);
	if (fd != -1) {
	switch (type) {
	case TYPE_DWORD:
	setValueDword(fd, atoi(value), addr);
	break;
	case TYPE_FLOAT:
	setValueFloat(fd, atof(value), addr);
	break;
	case TYPE_DOUBLE:
	setValueDouble(fd, atof(value), addr);
	break;
	case TYPE_WORD:
	setValueWord(fd, atoi(value), addr);
	break;	
	case TYPE_BYTE:
	setValueByte(fd, atoi(value), addr);
	break;	
	case TYPE_QWORD:
	setValueQword(fd, atoi(value), addr);
	break;		
	}
	}
	close(fd);
}


void setValueDword(int fd, DWORD value, unsigned long addr) {
	pwrite64(fd, &value, sizeof(DWORD), addr);
}


void setValueFloat(int fd, FLOAT value, unsigned long addr) {
	pwrite64(fd, &value, sizeof(FLOAT), addr);
}


void setValueDouble(int fd, DOUBLE value, unsigned long addr) {
	pwrite64(fd, &value, sizeof(DOUBLE), addr);
}

void setValueWord(int fd, WORD value, unsigned long addr) {
	pwrite64(fd, &value, sizeof(WORD), addr);
}

void setValueByte(int fd, BYTE value, unsigned long addr) {
	pwrite64(fd, &value, sizeof(BYTE), addr);
}

void setValueQword(int fd, QWORD value, unsigned long addr) {
	pwrite64(fd, &value, sizeof(QWORD), addr);
}



DWORD readDword(unsigned long addr) {
	int size = sizeof(DWORD);
	void *buf = (void *) malloc(size);
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd > 0) {
	pread64(fd, buf, size, addr);
	}
	free(buf);
	close(fd);
	return *(DWORD *) buf;
}

FLOAT readFloat(unsigned long addr) {
	int size = sizeof(FLOAT);
	void *buf = (void *) malloc(size);
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	pread64(fd, buf, size, addr);
	}
	free(buf);
	close(fd);
	return *(FLOAT *) buf;
}


DOUBLE readDouble(unsigned long addr) {
	int size = sizeof(DOUBLE);
	void *buf = (void *) malloc(size);
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd != -1) {
	pread64(fd, buf, size, addr);
	}
	free(buf);
	close(fd);
	return *(DOUBLE *) buf;
}

WORD readWord(unsigned long addr) {
	int size = sizeof(WORD);
	void *buf = (void *) malloc(size);
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd > 0) {
	pread64(fd, buf, size, addr);
	}
	free(buf);
	close(fd);
	return *(WORD *) buf;
}

BYTE readByte(unsigned long addr) {
	int size = sizeof(BYTE);
	void *buf = (void *) malloc(size);
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd > 0) {
	pread64(fd, buf, size, addr);
	}
	free(buf);
	close(fd);
	return *(BYTE *) buf;
}

QWORD readQword(unsigned long addr) {
	int size = sizeof(QWORD);
	void *buf = (void *) malloc(size);
	char memPath[1024];
	sprintf(memPath, "/proc/%d/mem", data.pid);
	int fd = open(memPath, O_RDONLY);
	if (fd > 0) {
	pread64(fd, buf, size, addr);
	}
	free(buf);
	close(fd);
	return *(QWORD *) buf;
}

void QK() {
	sresult.clear();
}


int SL() {
	return sresult.size();
}


unsigned long *getResult(int count) {
	unsigned long *result = (unsigned long *) malloc(count);
	for (int i = 0; i < count; i++) {
	result[i] = sresult[i];
	}
	free(result);
	return result;
}


void *thread(void *arg) {
	for (;;) {
	int count = item.size();
	if (count == 0) {
	break;
	}
	for (int i = 0; i < count; i++) {
	setValue(item[i].value, item[i].addr, item[i].type);
	if (!freeze) {
	break;
	}
	}
	}
}


void addListItem(char *value, unsigned long addr, int type) {
	Table table;
	table.value = value;
	table.addr = addr;
	table.type = type;
	item.push_back(table);
}


void removeListItem(unsigned long addr) {
	for (int i = 0; i < item.size(); i++) {
	if (addr == item[i].addr) {
	item.erase(item.begin()+i);
	break;
	}
	}
}


void startFreeze() {
	if (!freeze) {
	if (item.size() > 0) {
	freeze = true;
	pthread_t t;
	pthread_create(&t, NULL, thread, NULL);
	}
	}
}


void stopFreeze() {
	if (freeze) {
	if (item.size() == 0) {
	freeze = false;
	}
	}
}