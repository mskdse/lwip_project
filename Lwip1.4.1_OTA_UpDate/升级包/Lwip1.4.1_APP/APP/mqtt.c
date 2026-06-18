#include "mqtt.h"

/* 固定报头--剩余长度计算 */
static void Remaining_Len(uint32_t NumByte,uint8_t* retdata,uint8_t* size)
{
	uint8_t tmp;
	*size=0;
	do
	{
		if((NumByte/128)>0)
		{
			tmp=NumByte%128;
			retdata[*size]=tmp|0x80;
			*size=*size+1;
		}
		else
		{
			retdata[*size]=NumByte;
			*size=*size+1;
		}
		NumByte/=128;
	}while(NumByte);
}

/* 构建mqtt连接报文 */
void Mqtt_ConnectPacket(Clean_Type cleanflag,//是否清空会话
	                      will_Type  willflag,//是否用遗嘱
                        will_DateType willdata,//遗嘱主题
                        willretain_Type willret,//遗嘱保留
                        UsrName_Type unameflag, //是否用用户名
                        Passwd_Type pwordflag,//是否用密码
                        uint8_t *Client_identifier,//客户端标识符
												uint8_t *willtopic,//遗嘱主题	
												uint8_t* willmsg,//遗嘱消息
												uint8_t *usrname,//姓名
												uint8_t* password,//密码
                        uint16_t keeptime)//保活时间
{
	Pack_Type packtype=CONNECT;//固定报头---报文类型
	Message_Flag msgflag=CONNECT_FLag;//固定报头---报文标志位
	
	/* 连接报文的固定报头的剩余长度是可变报头
	   固定10字节+有效载荷，先解决可变报头
	*/
	uint8_t agreetment[10]={0x00,0x04,'M',
	                       'Q','T','T'};//可变报头---协议名
	
	agreetment[6]=0x04;//可变报头---级别
	
	agreetment[7]=0x00;//可变报头---连接标志,先给个默认值然后进行置位操作
  switch(cleanflag)
	{
		case Clean_Enable:
			agreetment[7]|=(0x01<<1);
			break;
		case Clean_Disable:
			agreetment[7]&=~(0x01<<1);
			break;
		default:break;
	}
	switch(willflag)
	{
		case will_Enable:
			agreetment[7]|=(0x01<<2);
		  switch(willdata)
			{
				case will_Q0s0:
					agreetment[7]&=~(0x01<<4);
		      agreetment[7]&=~(0x01<<3);
					break;
				case will_Q0s1:
					agreetment[7]&=~(0x01<<4);
		      agreetment[7]|=(0x01<<3);
					break;
				case will_Q0s2:
					agreetment[7]|=(0x01<<4);
		      agreetment[7]&=~(0x01<<3);
					break;
				default:break;
			}
			switch(willret)
			{
				case willretain_Enable:
					agreetment[7]|=(0x01<<5);
					break;
				case willretain_Disable:
					agreetment[7]&=~(0x01<<5);
					break;
				default:break;
			}
			break;
			
		case will_Disable:
			agreetment[7]&=~(0x01<<2);
		  agreetment[7]&=~(0x01<<3);
		  agreetment[7]&=~(0x01<<4);
		  agreetment[7]&=~(0x01<<5);
			break;
		
		default:break;
	}											 
	switch(unameflag)
	{
		case UsrName_Enable:
			agreetment[7]|=(0x01<<7);
			break;
		case UsrName_Disable:
			agreetment[7]&=~(0x01<<7);
			break;
		default:break;
	}
	switch(pwordflag)
	{
		case Passwd_Enable:
			agreetment[7]|=(0x01<<6);
			break;
		case Passwd_Disable:
			agreetment[7]&=~(0x01<<6);
			break;
		default:break;
	}
	
	agreetment[8]=(keeptime&0xff00)>>8;//可变报头---保持连接,分为高低两字节
  agreetment[9]=keeptime&0x00ff;	

  /* 接下来是有效载荷,可变报头的标志位决定了有效载荷的数据类型数量，如果全部
     使能的话，必须按照客户端标识符，遗嘱主题，遗嘱消息，用户名，密码这个顺序
	*/
  // 固定报头和有效载荷的初始长度计算
    uint8_t *payload = (uint8_t*)Mqtt_Malloc(256); // 分配最大 256 字节空间
    uint16_t payload_len = 0;

    // 客户端标识符
    uint16_t client_id_len = strlen((char*)Client_identifier);  // UTF-8 字符串长度
    payload[payload_len++] = client_id_len >> 8;
    payload[payload_len++] = client_id_len & 0xFF;
    memcpy(&payload[payload_len], Client_identifier, client_id_len);
    payload_len += client_id_len;

    // 遗嘱主题和消息
    if (willflag == will_Enable)
    {
        uint16_t willtopic_len = strlen((char*)willtopic);  // UTF-8 字符串长度
        payload[payload_len++] = willtopic_len >> 8;
        payload[payload_len++] = willtopic_len & 0xFF;
        memcpy(&payload[payload_len], willtopic, willtopic_len);
        payload_len += willtopic_len;

        uint16_t willmsg_len = strlen((char*)willmsg);  // UTF-8 字符串长度
        payload[payload_len++] = willmsg_len >> 8;
        payload[payload_len++] = willmsg_len & 0xFF;
        memcpy(&payload[payload_len], willmsg, willmsg_len);
        payload_len += willmsg_len;
    }

    // 用户名
    if (unameflag == UsrName_Enable)
    {
        uint16_t usrname_len = strlen((char*)usrname);  // UTF-8 字符串长度
        payload[payload_len++] = usrname_len >> 8;
        payload[payload_len++] = usrname_len & 0xFF;
        memcpy(&payload[payload_len], usrname, usrname_len);
        payload_len += usrname_len;
    }

    // 密码
    if (pwordflag == Passwd_Enable)
    {
        uint16_t pwd_len = strlen((char*)password);  // UTF-8 字符串长度
        payload[payload_len++] = pwd_len >> 8;
        payload[payload_len++] = pwd_len & 0xFF;
        memcpy(&payload[payload_len], password, pwd_len);
        payload_len += pwd_len;
    }

    // 剩余长度计算：可变报头(10字节) + 有效载荷长度
    uint32_t remain_len = 10 + payload_len;
    uint8_t remain_data[4] = {0};
    uint8_t remain_size = 0;
    Remaining_Len(remain_len, remain_data, &remain_size);

    // 生成最终的 MQTT 连接报文
    uint8_t *mqtt_packet = (uint8_t*)Mqtt_Malloc(512);  // 分配最大 512 字节空间
    uint16_t idx = 0;

    mqtt_packet[idx++] = (packtype << 4) | msgflag; // 固定报头首字节
    memcpy(&mqtt_packet[idx], remain_data, remain_size);
    idx += remain_size;
    memcpy(&mqtt_packet[idx], agreetment, 10);
    idx += 10;
    memcpy(&mqtt_packet[idx], payload, payload_len);
    idx += payload_len;

    // 发送 MQTT 连接报文
    Mqtt_SendData(mqtt_packet,idx);

    // 释放分配的内存
    Mqtt_Free(payload);
    Mqtt_Free(mqtt_packet);
}

/* 构建断开连接报文 */
void Mqtt_DisConnect(void)
{
	uint8_t pack[2];
	Pack_Type pingtype=DISCONNECT;
	Message_Flag msgflag=DISCONNECT_FLag;
	pack[0]=(pingtype<<4)|msgflag;
	pack[1]=0x00;
	/* 发送断开连接报文 */
	Mqtt_SendData(pack,2);
}

/* 连接确认，确定一下 */
void Mqtt_ConnectPacketACK(void)
{
	uint8_t conack[4];
	Mqtt_RecvData(conack,4);//连接确认固定是4字节
	printf("\r\nMqtt_ConnectPacketACK: 0x%x 0x%x 0x%x 0x%x",
																								conack[0],
																								conack[1],
																								conack[2],
																								conack[3]
	      );
	
	if( (((conack[0]&0xf0)>>4)==CONNACK) &&
  		((conack[0]&0x0f)==CONNACK_FLag) &&
       (conack[1]==0x02) )
	{
		if(conack[2]==0x00)
		{
			printf("\r\nClearing sessions is enabled");//启用了清空会话
		}
		else if(conack[2]==0x01)
		{
			printf("\r\nClearing sessions is not enabled");//未启用清空会话
		}
		
		if(conack[3]==0x00)
		{
			printf("\r\nThe connection has been accepted");//连接已接受
		}
		else if(conack[3]==0x01)
		{
			printf("\r\nThe protocol version is incorrect");//协议版本不对
		}
		else if(conack[3]==0x02)
		{
			printf("\r\nThe client identifier is incorrect");//客户端标识符不对
		}
		else if(conack[3]==0x03)
		{
			printf("\r\nThe server is unavailable");//服务端不可用
		}
		else if(conack[3]==0x04)
		{
			printf("\r\nThe password is incorrect");//密码不对
		}
		else if(conack[3]==0x05)
		{
			printf("\r\nThe client is not authorized");//客户端未授权
		}
  }
	else
	{
		printf("\r\nMqtt_ConnectPacketACK->Error");
	}
}

/* 构建心跳包报文 */
void Mqtt_PingREG(void)
{
	uint8_t pack[2];
	Pack_Type pingtype=PINGREQ;
	Message_Flag msgflag=PINGREQ_FLag;
	pack[0]=(pingtype<<4)|msgflag;
	pack[1]=0x00;
	/* 发送心跳包 */
	Mqtt_SendData(pack,2);
}

/* 心跳包应答 */
void Mqtt_PingREGACK(void)
{
	uint8_t pingack[2];
	Mqtt_RecvData(pingack,2);
	printf("\r\nMqtt_PingREGACK: 0x%x 0x%x",
																 pingack[0],
																 pingack[1]
	      );
	
 if( (((pingack[0]&0xf0)>>4)==PINGRESP) &&
  		((pingack[0]&0x0f)==PINGRESP_FLag) &&
       (pingack[1]==0x00) )
	{
		printf("\r\nMqtt_PingREGACK->OK\r\n");
	}
	else
	{
		printf("\r\nMqtt_PingREGACK->Error\r\n");
	}
}

/* 构建订阅主题报文 */
void Mqtt_SubScribe(uint16_t SubClienId,//订阅方的报文标识符，自己定义
	                  SubTopSeve_Type* subtopseve,//主题和质量的对
                    uint8_t Numstopseve)//主题和质量的对的质量
{
	Pack_Type packtype=SUBSCRIBE;//固定报头---报文类型
	Message_Flag msgflag=SUBSCRIBE_FLag;//固定报头---报文标志位
	
	/* 订阅报文的固定报头的剩余长度是可变报头
	   固定2字节+有效载荷，先解决可变报头
	*/
	uint8_t agreetment[2]={((SubClienId&0xff00)>>8),
	                        (SubClienId&0x00ff)};//可变报头---报文标识符的高低字节
	
	/* 接下来处理有效载荷 */
	uint16_t loadlen=0;//有效载荷长度
	uint8_t i=0;
	loadlen=loadlen+Numstopseve*3;//先计算全部高低字节+服务质量的字节数
  for(i=0;i<Numstopseve;i++)
		loadlen=loadlen+strlen((char*)subtopseve[i].Topic);
	uint8_t* payload=Mqtt_Malloc(loadlen);//按字节分配内存，接下来拼接有效载荷,MSB+LSB+Topic+服务质量为一对
									
	uint16_t offset=0;
	for(i=0;i<Numstopseve;i++)
	{
		uint16_t topic_len = strlen((char*)subtopseve[i].Topic);
		payload[offset++] = (topic_len >> 8);
		payload[offset++] = (topic_len & 0xFF);
		memcpy(&payload[offset], subtopseve[i].Topic, topic_len);
		offset += topic_len;
		payload[offset++] = subtopseve[i].Seve;
	}
	
	/* 计算剩余长度 */
	uint32_t remain_len = 2 + loadlen; // 可变报头(2字节) + 有效载荷
	uint8_t remain_data[4] = {0};
	uint8_t remain_size = 0;
	Remaining_Len(remain_len, remain_data, &remain_size);
	
	/* 生成最终报文 */
	uint8_t* mqtt_packet = Mqtt_Malloc(2 + remain_size + 2 + loadlen);
	uint16_t idx = 0;
	mqtt_packet[idx++] = (packtype<<4)|msgflag;//固定报头首字节
	memcpy(&mqtt_packet[idx], remain_data, remain_size);
	idx += remain_size;
	memcpy(&mqtt_packet[idx], agreetment, 2);
	idx += 2;
	memcpy(&mqtt_packet[idx], payload, loadlen);
	idx += loadlen;

	/* 发送订阅主题报文 */
	Mqtt_SendData(mqtt_packet, idx);

	/* 释放内存 */
	Mqtt_Free(payload);	
	Mqtt_Free(mqtt_packet);																								
}

/* 订阅确认 */
void Mqtt_SubScribeGACK(uint16_t SubClienId)
{
	uint8_t pingack[5];
	Mqtt_RecvData(pingack,5);
	printf("\r\nMqtt_SubScribeGACK: 0x%x 0x%x 0x%x 0x%x 0x%x",
																								 pingack[0],
																								 pingack[1],
																								 pingack[2],
																								 pingack[3],
																								 pingack[4]
	      );
	
	if( (((pingack[0]&0xf0)>>4)==SUBACK) &&
  		((pingack[0]&0x0f)==SUBACK_FLag) &&
       (pingack[1]==0x03) )
	{
		if( (pingack[2]==((SubClienId&0xff00)>>8)) &&
    		(pingack[3]==(SubClienId&0x00ff)) )
		{
			if(pingack[4]==Seve_Qs0)
			{
				printf("\r\n Mqtt_SubScribeGACK Seve_Qs0");
			}
			else if(pingack[4]==Seve_Qs1)
			{
				printf("\r\n Mqtt_SubScribeGACK Seve_Qs1");
			}
			else if(pingack[4]==Seve_Qs2)
			{
				printf("\r\n Mqtt_SubScribeGACK Seve_Qs2");
			}
			else
			{
				printf("\r\n Mqtt_SubScribeGACK Failure");
			}
		}
	}
	else
	{
		printf("\r\n Mqtt_SubScribeGACK->Error");
	}
}

/* 构建取消订阅报文 */
void Mqtt_UnSubScribe(uint16_t SubClienId,//订阅方的报文标识符，要求一致
	                    uint8_t** TopicArr,//二维数组，每一维都是字符串
                      uint16_t NumTopic)//有多少维，相当于多少个字符串
{
	Pack_Type packtype=UNSUBSCRIBE;//固定报头---报文类型
	Message_Flag msgflag=UNSUBSCRIBE_FLag;//固定报头---报文标志位
	
	/* 订阅报文的固定报头的剩余长度是可变报头
	   固定2字节+有效载荷，先解决可变报头
	*/
	uint8_t agreetment[2]={((SubClienId&0xff00)>>8),
	                        (SubClienId&0x00ff)};//可变报头---报文标识符的高低字节
	
	/* 接下来处理有效载荷 */
	uint16_t loadlen=0;//有效载荷长度
	uint8_t i=0;
	loadlen=loadlen+NumTopic*2;//先计算全部高低字节
  for(i=0;i<NumTopic;i++)
		loadlen=loadlen+strlen((char*)TopicArr[i]);
	uint8_t* payload=Mqtt_Malloc(loadlen);//按字节分配内存，接下来拼接有效载荷,MSB+LSB+Topic+服务质量为一对
									
	uint16_t offset=0;
	for(i=0;i<NumTopic;i++)
	{
		uint16_t topic_len = strlen((char*)TopicArr[i]);
		payload[offset++] = (topic_len >> 8);
		payload[offset++] = (topic_len & 0xFF);
		memcpy(&payload[offset], TopicArr[i], topic_len);
		offset += topic_len;
	}
	
	/* 计算剩余长度 */
	uint32_t remain_len = 2 + loadlen; // 可变报头(2字节) + 有效载荷
	uint8_t remain_data[4] = {0};
	uint8_t remain_size = 0;
	Remaining_Len(remain_len, remain_data, &remain_size);
	
	/* 生成最终报文 */
	uint8_t* mqtt_packet = Mqtt_Malloc(2 + remain_size + 2 + loadlen);
	uint16_t idx = 0;
	mqtt_packet[idx++] = (packtype<<4)|msgflag;//固定报头首字节
	memcpy(&mqtt_packet[idx], remain_data, remain_size);
	idx += remain_size;
	memcpy(&mqtt_packet[idx], agreetment, 2);
	idx += 2;
	memcpy(&mqtt_packet[idx], payload, loadlen);
	idx += loadlen;

	/* 发送订阅主题报文 */
	Mqtt_SendData(mqtt_packet, idx);

	/* 释放内存 */
	Mqtt_Free(payload);	
	Mqtt_Free(mqtt_packet);
}

/* 取消订阅确认 */
void Mqtt_UnSubScribeGACK(uint16_t SubClienId)
{
	uint8_t pingack[4];
	Mqtt_RecvData(pingack,4);
	printf("\r\nMqtt_UnSubScribeGACK: 0x%x 0x%x 0x%x 0x%x ",
																							 pingack[0],
																							 pingack[1],
																							 pingack[2],
																							 pingack[3]
	      );
	if( (((pingack[0]&0xf0)>>4)==UNSUBACK) &&
  		((pingack[0]&0x0f)==UNSUBACK_FLag) &&
       (pingack[1]==0x02) )
	{
		if( (pingack[2]==((SubClienId&0xff00)>>8)) &&
    		(pingack[3]==(SubClienId&0x00ff)) )
		{
			printf("\r\n Mqtt_UnSubScribeGACK->OK");
	  }
  }
	else
	{
		printf("\r\n Mqtt_UnSubScribeGACK->Error");
	}
}

/* 构建发布报文 */
void Mqtt_PUBLISH(Message_Flag dupqsre,//固定报头的报文标志位
	                uint8_t *Topic,//主题
                  uint16_t PublishID,//可能有的报文标识符
                  uint8_t *Msg)//有效载荷的消息
{
	Pack_Type packtype=PUBLISH;//固定报头---报文类型
	Message_Flag msgflag=dupqsre;//固定报头---报文标志位,只能选择质量+重复分发+保留的16种标志位之一
	
	/* 发布报文的固定报头的剩余长度是可变报头
	  主题名+有可能有的报文标识符(报文等级是1/2)，先解决可变报头
	*/
	uint8_t* agreetment=NULL;//可变报头指针
	uint16_t topic_len = strlen((char*)Topic);
	uint16_t agreelen = 0;

	if(dupqsre==PUBLISH_FLag2  || dupqsre==PUBLISH_FLag3  ||
  	 dupqsre==PUBLISH_FLag4  || dupqsre==PUBLISH_FLag5  ||
	   dupqsre==PUBLISH_FLag10 || dupqsre==PUBLISH_FLag11 ||
  	 dupqsre==PUBLISH_FLag12 || dupqsre==PUBLISH_FLag13  )//质量1或者2，存在报文标识符
	{
		agreelen = 2 + topic_len + 2;
		agreetment = Mqtt_Malloc(agreelen);
		agreetment[0]=(topic_len&0xff00)>>8;
		agreetment[1]=topic_len&0x00ff;
		memcpy(&agreetment[2], Topic, topic_len);
		agreetment[2+topic_len] = (PublishID >> 8) & 0xFF;
		agreetment[3+topic_len] = PublishID & 0xFF;
	}
	else if(dupqsre==PUBLISH_FLag0  || dupqsre==PUBLISH_FLag1 ||
  	      dupqsre==PUBLISH_FLag8  || dupqsre==PUBLISH_FLag9  )//质量0,抛弃报文标识符
	{
		agreelen = 2 + topic_len;
		agreetment = Mqtt_Malloc(agreelen);
		agreetment[0]=(topic_len&0xff00)>>8;
		agreetment[1]=topic_len&0x00ff;
		memcpy(&agreetment[2], Topic, topic_len);
	}
	
	/* 接下来处理有效载荷 */
	uint16_t payload_len = strlen((char*)Msg);
	uint8_t* payload = Mqtt_Malloc(payload_len);
	memcpy(payload, Msg, payload_len);

	/* 固定报头剩余长度 = 可变报头长度 + 有效载荷长度 */
	uint32_t remaining_len = agreelen + payload_len;
	uint8_t rem_len_bytes[4];
	uint8_t rem_len_size = 0;
	Remaining_Len(remaining_len, rem_len_bytes, &rem_len_size);//用你写的函数

	/* 开始组装整个报文 */
	uint16_t total_len = 1 + rem_len_size + agreelen + payload_len;
	uint8_t* mqttbuf = Mqtt_Malloc(total_len);
	if(mqttbuf == NULL) return;

	uint16_t offset = 0;
	uint8_t header_byte = (packtype << 4) | msgflag;
	mqttbuf[offset++] = header_byte;

	for(uint8_t i = 0; i < rem_len_size; i++)
		mqttbuf[offset++] = rem_len_bytes[i];

	for(uint16_t i = 0; i < agreelen; i++)
		mqttbuf[offset++] = agreetment[i];

	for(uint16_t i = 0; i < payload_len; i++)
		mqttbuf[offset++] = payload[i];

	/* 通过TCP发送完整报文 */
	Mqtt_SendData(mqttbuf,total_len);

	/* 清理动态内存 */
	Mqtt_Free(agreetment);
	Mqtt_Free(payload);
	Mqtt_Free(mqttbuf);
}

/* 质量等级1的PUBLISH报文的ACK应答报文 */
void Mqtt_PUBLISHACK(uint16_t PublishID)
{
	uint8_t pingack[4];
	Mqtt_RecvData(pingack,4);
	printf("\r\nPUBLISHACK: 0x%x 0x%x 0x%x 0x%x ",
																		 pingack[0],
																		 pingack[1],
																		 pingack[2],
																		 pingack[3]
	      );
	if( (((pingack[0]&0xf0)>>4)==PUBACK) &&
  		((pingack[0]&0x0f)==PUBACK_FLag) &&
       (pingack[1]==0x02) )
	{
		if( (pingack[2]==((PublishID&0xff00)>>8)) &&
    		(pingack[3]==(PublishID&0x00ff)) )
		{
			printf("\r\n PUBLISHACK->OK");
	  }
  }
	else
	{
		printf("\r\n PUBLISHACK->Error");
	}
}
