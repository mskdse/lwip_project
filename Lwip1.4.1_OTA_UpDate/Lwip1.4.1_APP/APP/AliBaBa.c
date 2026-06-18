#include "AliBaBa.h"

/* 发布MQTT连接报文连接阿里巴巴云平台 */
void AliBaBa_Connect(void)
{
	/* 发布MQTT连接报文 */
	 Mqtt_ConnectPacket(
				              (Clean_Type      )Clean_Enable,//使能清空会话
	                    (will_Type       )will_Disable,//失能遗嘱机制，以下遗嘱设定全部无效
	                    (will_DateType   )will_Q0s0, //遗嘱质量为0                
											(willretain_Type )willretain_Disable,//失能遗嘱保留
	                    (UsrName_Type    )UsrName_Enable,//使能用户名
											(Passwd_Type     )Passwd_Enable,//使能密钥
											(uint8_t *       )Ali_clientId,//客户端标识符
											(uint8_t *       )NULL,//无遗嘱主题	
											(uint8_t *       )NULL,//无遗嘱消息	
											(uint8_t *       )Ali_username,//姓名
											(uint8_t *       )Ali_passwd,//密码
											(uint16_t        )250//保活时间
				            );
	
	  /* 连接确认 */
	  Mqtt_ConnectPacketACK();
}

/* 阿里巴巴订阅相关信息，一次订阅一个 */
void AliBaBa_SubTopic(uint8_t* topic,uint16_t id,Seve_Type qs)
{
	SubTopSeve_Type topicsevearr;
	topicsevearr.Topic=topic;
	topicsevearr.Seve=qs;
	/* 订阅相关主题 */
	Mqtt_SubScribe(
								 (uint16_t        )id,
								 (SubTopSeve_Type*)&topicsevearr,
								 (uint8_t         )1
	              );
	Mqtt_SubScribeGACK(id);//订阅确认
}

/* 阿里巴巴发布版本号,质量等级为1带应答 */
void AliBaBa_PubQS1_Version(char* version,uint16_t id)
{
	uint8_t paylod[65];
	sprintf((char*)paylod,"{\"id\":\"1450\",\"params\":{\"version\":\"%s\"}}",version);
	
	/* 发布版本号，质量为1 */
	Mqtt_PUBLISH(
							  (Message_Flag)PUBLISH_FLag2,
								(uint8_t *   )Ali_OTAPubVer,
								(uint16_t    )id,
								(uint8_t *   )paylod
	            );
	
	/* 质量为1带发布应答 */
	Mqtt_PUBLISHACK(id);
}

/* 阿里巴巴主动发起下载请求 */
void AliBaBa_PubURLDowndreq(void)
{
	uint8_t paylod[128];
	sprintf((char*)paylod,"{\"id\":\"148594\",\"params\": {},\"method\":\"thing.ota.firmware.get\"}");
	
	/* 发布主动发起下载请求无需应答 */
	Mqtt_PUBLISH(
							 (Message_Flag )PUBLISH_FLag0,
							 (uint8_t *    )Ali_OTAURLPub,
							 (uint16_t     )0x00,
							 (uint8_t *    )paylod
	            );
}

/* 阿里巴巴发布分片下载信息包,质量等级为0 */
void AliBaBa_PubQS0_DowInfo(uint32_t streamID,uint32_t size,uint32_t offset)
{
	uint8_t paylod[192];
	sprintf((char*)paylod,"{\"id\":\"197411\",\"params\":{\"fileInfo\":{\"streamId\":%d,\"fileId\":1},\"fileBlock\":{\"size\":%d,\"offset\":%d}}}",streamID,size,offset);
	
	/* 发布下载包信息无需应答 */
	Mqtt_PUBLISH(
								(Message_Flag )PUBLISH_FLag0,
								(uint8_t *    )Ali_OTAFileDownd,
								(uint16_t     )0x00,
								(uint8_t *    )paylod
	            );
}

void AliBaBa_PingReg(void)
{
	/* 发布心跳包 */
	Mqtt_PingREG();
	/* 带心跳应答 */
	Mqtt_PingREGACK();
}

/* 传递温湿度和开关灯只用质量0 */
void AliBaBa_PubQs0_temphumiled(float* temp,uint8_t* humi,uint8_t* led_state)
{
	char payload[192];
	char params[96] = {0};  // 预估最多使用约 66 字符，预留冗余到 96
	int first = 1;

	strcat(params, "{");

	if (led_state != NULL) {
			char buf[24];
			snprintf(buf, sizeof(buf), "\"LightSwitch\":%d", *led_state);
			strcat(params, buf);
			first = 0;
	}

	if (temp != NULL) {
			char buf[32];
			snprintf(buf, sizeof(buf), "%s\"CurrentTemperature_1\":%.2f", first ? "" : ",", *temp);
			strcat(params, buf);
			first = 0;
	}

	if (humi != NULL) {
			char buf[24];
			snprintf(buf, sizeof(buf), "%s\"mhumi\":%d", first ? "" : ",", *humi);
			strcat(params, buf);
	}

	strcat(params, "}");  // 结束 params 对象

	snprintf(payload, sizeof(payload),
			"{\"method\":\"thing.event.property.post\",\"id\":\"5127\",\"params\":%s,\"version\":\"1.0.0\"}",
			params
	);
  
	/* 质量为0，无需应答 */
	Mqtt_PUBLISH(
							 (Message_Flag)PUBLISH_FLag0,
							 (uint8_t *   )Ali_PostTopic,
							 (uint16_t    )0x00,
							 (uint8_t *   )(uint8_t*)payload
	            );
}
