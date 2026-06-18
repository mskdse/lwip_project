#ifndef  _MQTT_H_
#define  _MQTT_H_

#include "mqtt_memctrl.h"
#include "mqtt_trasmit.h"
#include <string.h>


/* 固定报头--报文类型 */
typedef enum{
	Reserved=0x0,//禁止 保留
	CONNECT,//客户端到服务端 客户端请求连接服务端
	CONNACK,//服务端到客户端 连接报文确认
  PUBLISH,//两个方向都允许 发布消息
  PUBACK,// 两个方向都允许 QoS 1 消息发布收到确认
  PUBREC,//两个方向都允许 发布收到（保证交付第一步）
  PUBREL,//两个方向都允许 发布释放（保证交付第二步）
	PUBCOMP,//两个方向都允许 QoS 2 消息发布完成（保证交互第三步）
	SUBSCRIBE,//客户端到服务端 客户端订阅请求
	SUBACK,//服务端到客户端 订阅请求报文确认
	UNSUBSCRIBE,//客户端到服务端 客户端取消订阅请求
	UNSUBACK,//服务端到客户端 取消订阅报文确认
	PINGREQ,//客户端到服务端 心跳请求
	PINGRESP,// 服务端到客户端 心跳响应
	DISCONNECT,//客户端到服务端 客户端断开连接
	Reservedforid//禁止 保留
}Pack_Type;

/* 固定报头--报文标志位,除了发布报文的标志位
   其他全部固定，发布报文的标志位是
   DUP1 QoS2 QoS2 RETAIN3，共有16种枚举
   DUP是重复分发标志位，RETAIN是报文保留标志
*/
typedef enum{
	CONNECT_FLag=0x0,
	CONNACK_FLag=0x0,
	PUBLISH_FLag0=0x0,//质量等级为0，重复分发为0，报文保留为0
	PUBLISH_FLag1=0x1,//质量等级为0，重复分发为0，报文保留为1
	PUBLISH_FLag2=0x2,//质量等级为1，重复分发为0，报文保留为0
	PUBLISH_FLag3=0x3,//质量等级为1，重复分发为0，报文保留为1
	PUBLISH_FLag4=0x4,//质量等级为2，重复分发为0，报文保留为0
	PUBLISH_FLag5=0x5,//质量等级为2，重复分发为0，报文保留为1
	PUBLISH_FLag6=0x6,//质量等级为保留，重复分发为0，报文保留为0
	PUBLISH_FLag7=0x7,//质量等级为保留，重复分发为0，报文保留为1
	PUBLISH_FLag8=0x8,//质量等级为0，重复分发为1，报文保留为0
	PUBLISH_FLag9=0x9,//质量等级为0，重复分发为1，报文保留为1
	PUBLISH_FLag10=0xa,//质量等级为1，重复分发为1，报文保留为0
	PUBLISH_FLag11=0xb,//质量等级为1，重复分发为1，报文保留为1
	PUBLISH_FLag12=0xc,//质量等级为2，重复分发为1，报文保留为0
	PUBLISH_FLag13=0xd,//质量等级为2，重复分发为1，报文保留为1
	PUBLISH_FLag14=0xe,//质量等级为保留，重复分发为1，报文保留为0
	PUBLISH_FLag15=0xf,//质量等级为保留，重复分发为1，报文保留为1
	PUBACK_FLag=0x0,
	PUBREC_FLag=0x0,
	PUBREL_FLag=0x2,
	PUBCOMP_FLag=0x0,
	SUBSCRIBE_FLag=0x2,
	SUBACK_FLag=0x0,
	UNSUBSCRIBE_FLag=0x2,
	UNSUBACK_FLag=0x0,
	PINGREQ_FLag=0x0,
	PINGRESP_FLag=0x0,
	DISCONNECT_FLag=0x0,
}Message_Flag;

/* 连接报文可变报头---连接标志的全部定义 */
typedef enum{
	Clean_Disable=0,
	Clean_Enable
}Clean_Type;//是否使能清理会话
typedef enum{
	will_Disable=0,
	will_Enable
}will_Type;//是否使能遗嘱
typedef enum{
	will_Q0s0=0,
	will_Q0s1,
	will_Q0s2
}will_DateType;//遗嘱等级的枚举,遗嘱等级没有3，3属于保留
typedef enum{
	willretain_Disable=0,
	willretain_Enable
}willretain_Type;//是否使能遗嘱保留
typedef enum{
	UsrName_Disable=0,
	UsrName_Enable
}UsrName_Type;//是否使能用户名
typedef enum{
	Passwd_Disable=0,
	Passwd_Enable
}Passwd_Type;//是否使能密码

/* 订阅报文的主题和质量要求结构体 */
typedef enum{
	Seve_Qs0=0,
	Seve_Qs1,
	Seve_Qs2
}Seve_Type;
typedef struct{
	uint8_t* Topic;
	Seve_Type Seve;
}SubTopSeve_Type;


/* 构建mqtt连接报文和断开连接报文和连接应答报文 */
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
                        uint16_t keeptime);//保活时间
void Mqtt_DisConnect(void);
void Mqtt_ConnectPacketACK(void);

/* 构建心跳包报文和心跳应答 */
void Mqtt_PingREG(void);
void Mqtt_PingREGACK(void);

/* 构建订阅主题报文和订阅确认 */
void Mqtt_SubScribe(uint16_t SubClienId,//订阅方的报文标识符，自己定义
	                  SubTopSeve_Type* subtopseve,//主题和质量的对
                    uint8_t Numstopseve);//主题和质量的对的质量;
void Mqtt_SubScribeGACK(uint16_t SubClienId);//与上面定义的ID一致

/* 构建取消订阅报文和取消订阅确认 */
void Mqtt_UnSubScribe(uint16_t SubClienId,//订阅方的报文标识符，要求一致
	                    uint8_t** TopicArr,//二维数组，每一维都是字符串
                      uint16_t NumTopic);//有多少维，相当于多少个字符串
void Mqtt_UnSubScribeGACK(uint16_t SubClienId);//与上面定义的ID一致

/* 构建发布报文 */
void Mqtt_PUBLISH(Message_Flag dupqsre,//固定报头的报文标志位
	                uint8_t *Topic,//主题
                  uint16_t PublishID,//可能有的报文标识符
                  uint8_t *Msg);//有效载荷的消息
void Mqtt_PUBLISHACK(uint16_t PublishID);

#endif
