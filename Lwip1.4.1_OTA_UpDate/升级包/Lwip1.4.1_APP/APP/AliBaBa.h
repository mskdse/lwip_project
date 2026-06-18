#ifndef  _ALIBABA_H_
#define  _ALIBABA_H_

#include "mqtt.h"

#define ProductKey     "k15i4FREcNK"
#define DeviceName     "Myhome"
#define DeviceSecret   "be35035a88b2e8275b7bd84c1682f345"

#define Ali_clientId   ProductKey "." DeviceName "|securemode=2,signmethod=hmacsha1,timestamp=1746126652772|"
#define Ali_username   DeviceName "&" ProductKey
#define Ali_HostUrl    ProductKey ".iot-as-mqtt.cn-shanghai.aliyuncs.com"
#define Ali_DeaultIP   "106.15.229.25"
#define Ali_passwd     "6ED3DD88010217EE025D167BEA9185D90CEE273F"
#define Ali_Port       1883

/* 普通的物模型的主题 */
#define Ali_SetTopic   "/sys/"ProductKey"/"DeviceName"/thing/service/property/set"//订阅云平台下发
#define Ali_PostTopic  "/sys/"ProductKey"/"DeviceName"/thing/event/property/post"//发布信息

/* OTA相关主题 */
#define Ali_OTAPubVer  "/ota/device/inform/"ProductKey"/"DeviceName//发布版本号
#define Ali_OTAUpdate  "/ota/device/upgrade/"ProductKey"/"DeviceName//订阅升级包存储URL
#define Ali_OTAProges  "/ota/device/progress/"ProductKey"/"DeviceName//发布进度

#define Ali_OTAURLPub  "/sys/"ProductKey"/"DeviceName"/thing/ota/firmware/get"//发布主动发起升级包信息请求
#define Ali_OTAURLSub  "/sys/"ProductKey"/"DeviceName"/thing/ota/firmware/get_reply"//订阅主动发起升级包请求得到到包信息

#define Ali_OTAFileDownd "/sys/"ProductKey"/"DeviceName"/thing/file/download"//发布分片下载请求
#define Ali_OTAFileDowndRet "/sys/"ProductKey"/"DeviceName"/thing/file/download_reply"//订阅下载包信息

typedef struct{
	uint32_t size;//长度
	uint32_t stremid;//包的ID
	char version[16];//版本
}Ali_OTAinfo;//OTA的URL的信息

void AliBaBa_Connect(void);
void AliBaBa_SubTopic(uint8_t* topic,uint16_t id,Seve_Type qs);
void AliBaBa_PubQS1_Version(char* version,uint16_t id);
void AliBaBa_PubURLDowndreq(void);
void AliBaBa_PubQS0_DowInfo(uint32_t streamID,uint32_t size,uint32_t offset);
void AliBaBa_PingReg(void);
void AliBaBa_PubQs0_temphumiled(float* temp,uint8_t* humi,uint8_t* led_state);


#endif
