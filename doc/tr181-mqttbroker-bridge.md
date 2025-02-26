# **TR181 MQTT Broker bridge**
[Requirements](#tr181mqttbrokerbridge-requirements) 

[Introduction and High-Level Description](#tr181mqttbrokerbridge-introductionandhigh-leveldescription)

[Use Case Definition](#tr181mqttbrokerbridge-usecasedefinition)

[References](#tr181mqttbrokerbridge-references)

[Architecture](#tr181mqttbrokerbridge-architecture) 

[Architecture Design](#tr181mqttbrokerbridge-architecturedesign) 

[Multiple Bridged Server support.](#tr181mqttbrokerbridge-multiplebridgedserversupport.)

[Topic management](#tr181mqttbrokerbridge-topicmanagement)

[Authentication Capabilities](#tr181mqttbrokerbridge-authenticationcapabilities)

[MQTT Bridge Stats and Status information](#tr181mqttbrokerbridge-mqttbridgestatsandstatusinformation)

[Implementation](#tr181mqttbrokerbridge-implementation) 

[Data Model](#tr181mqttbrokerbridge-datamodel)

[Low-Level API](#tr181mqttbrokerbridge-low-levelapi)

[API](#tr181mqttbrokerbridge-api)

[Files](#tr181mqttbrokerbridge-files)

[Firewall](#tr181mqttbrokerbridge-firewall)

[Dependants and Dependencies](#tr181mqttbrokerbridge-dependantsanddependencies) 

[Dependants](#tr181mqttbrokerbridge-dependants)

[Dependencies](#tr181mqttbrokerbridge-dependencies)

[Configuration](#tr181mqttbrokerbridge-configuration)

[Backup/Restore, Upgrade, Reset](#tr181mqttbrokerbridge-backup/restore,upgrade,reset)

[Web UI](#tr181mqttbrokerbridge-webui)

[Considerations](#tr181mqttbrokerbridge-considerations) 

[IPv6](#tr181mqttbrokerbridge-ipv6)

[Packet Acceleration](#tr181mqttbrokerbridge-packetacceleration)

[Memory Usage](#tr181mqttbrokerbridge-memoryusage)

[Boot Time](#tr181mqttbrokerbridge-boottime)

[Security](#tr181mqttbrokerbridge-security)

[Remote Management](#tr181mqttbrokerbridge-remotemanagement)

[Operational Monitoring](#tr181mqttbrokerbridge-operationalmonitoring)

[Quality](#tr181mqttbrokerbridge-quality) 

[Project Reference Configuration](#tr181mqttbrokerbridge-projectreferenceconfiguration)

[Build-time Checks](#tr181mqttbrokerbridge-build-timechecks)

[Run-time Checks](#tr181mqttbrokerbridge-run-timechecks)

[Unit Tests](#tr181mqttbrokerbridge-unittests)

[Logging and Debugging](#tr181mqttbrokerbridge-logginganddebugging)

[Functional Tests](#tr181mqttbrokerbridge-functionaltests)

[CI Tests](#tr181mqttbrokerbridge-citests)

[Certification](#tr181mqttbrokerbridge-certification)

[Design Review Documentation](#tr181mqttbrokerbridge-designreviewdocumentation)
# <a name="tr181mqttbrokerbridge-requirements"></a>**Requirements**
## <a name="tr181mqttbrokerbridge-introductionandhigh-leveldescription"></a>**Introduction and High-Level Description**
The goal of this feature is to implement the MQTT broker bridge feature to enable two (or more) brokers to talk to each other. This feature is interesting in order to reduce the number of MQTT connections starting from a device.

Mosquitto provides this functionality in its open source daemon, Tr181-mqttbroker will provide a TR181 Compliant HL API to make the service configurable.
## <a name="tr181mqttbrokerbridge-usecasedefinition"></a>**Use Case Definition[](https://prplfoundationcloud.atlassian.net/issues/?jql=key%20in%20\(%22PCF-1221%22\)%20ORDER%20BY%20type%2C%20created%20DESC)**
<https://prplfoundationcloud.atlassian.net/issues/?jql=key%20in%20(%22PCF-1221%22)%20ORDER%20BY%20type%2C%20created%20DESC> 

- It must be possible to define a bridge configuration per broker Instance.
  - Per bridge configuration, multiple MQTT server configurations must be supported.
  - It must be possible to support a preconfigured configuration, loaded from defaults odl file.
  - It must be possible to support dynamically adding and removing bridge and bridge servers.
- Load balancing between multiple remote servers, as per TR-181 DM, must be supported*.*
  - Important: mosquitto supports Round Robin server selection, not Per Priority/Weight as defined in TR181
- The bridge configurations must be reboot (and upgrade) persistent.
  - All parameters which are marked %upc or %usersetting must be upgrade persistent.
- Dynamic reconfiguration must be possible.
- It must be possible to configure different Topic management, it must be possible to configure Topic "Directions" (in, out, both)
- The focus is on MQTT version 5.0.
- Bridge server addresses must be either specified by an FQDN or by an IP(v4/v6) address.
- It must be possible to handle MQTT subscriptions as defined in the data model configuration.
- Bridge Status Parameter must be automatically updated.
- Only username/password authentication is supported.
## <a name="tr181mqttbrokerbridge-references"></a>**References**
<https://usp-data-models.broadband-forum.org/tr-181-2-18-1-usp.html#D.Device:2.Device.MQTT.Broker.Bridge.>
# <a name="tr181mqttbrokerbridge-architecture"></a>**Architecture**
![Broker Bridge Architecture diagram](image/MQTTBrokerBridgeArchitecture.png)
## <a name="tr181mqttbrokerbridge-architecturedesign"></a>**Architecture Design**
The architecture diagram of a MQTT Broker Bridge is very similar on that of the MQTT Broker. So all features applicable for the TR181-MQTT Broker are also applicable on TR181-Broker Bridge.

But instead of:

- MQTT Client A → MQTT Broker → MQTT Client B

It will be possible to support the following setup:

- MQTT Client A → MQTT Broker C (Bridge) → MQTT Broker D → MQTT Client B.

The MQTT broker bridge is a feature which is supported by the mosquitto broker. (<https://mosquitto.org/> ). The TR181 MQTT broker act as a front-end for this implementation. Therefor the MQTT bridge functionality is configured in the TR181 MQTT Broker plugin.
### <a name="tr181mqttbrokerbridge-multiplebridgedserversupport."></a>**Multiple Bridged Server support.**
The Broker can be configured with multiple server support. It is possible to dynamically add one or more servers to an MQTT broker Bridge. The Priority and the selection mechanism can be configured.
### <a name="tr181mqttbrokerbridge-topicmanagement"></a>**Topic management**
The MQTT Broker is quite flexible in the configuration of Topics . Per Bridged Server, a number of Subscriptions and corresponding Parameters can be forwarded.

- The Direction: In, Out, Both
- A Prefix can be added to the Topics.
- The allowed topics can be configured.
### <a name="tr181mqttbrokerbridge-authenticationcapabilities"></a>**Authentication Capabilities**
In the current TR181 Data model, thus also in the current MQTT broker implementation, the MQTT Broker configuration is limited to username/password authentication.
### <a name="tr181mqttbrokerbridge-mqttbridgestatsandstatusinformation"></a>**MQTT Bridge Stats and Status information**
MQTT Bridge Status information is retrieved parsing the output of the MQTT broker command, so far this is the only way forward, in the longer term we might think of adding an (u)bus connector to the broker.
# <a name="tr181mqttbrokerbridge-implementation"></a>**Implementation**
## <a name="tr181mqttbrokerbridge-datamodel"></a>**Data Model**
|Name|Type|W/P/V|Description|Legal Values/Default|Action on Add/Delete/Modify|
| :- | :- | :- | :- | :- | :- |
|**MQTTBroker**|**Object**|**RP**|**MQTTBroker Contains a list of configured MQTT brokers.**|**–**||
|addBroker()|function|–|<p>*bool* **addBroker**(*in string* alias, *in variant* broker)</p><p>**alias**: The broker identification.<br>**broker**: The broker configuration<br>**returns**: uint32\_t 0 if the broker is added.</p>|–|–|
|deleteBroker()|function|–|<p>*bool* **deleteBroker**(*in string* alias)</p><p>**alias**: The broker identification.<br>**returns**: uint32\_t 0 if the broker is added.</p>|–|–|
|getBroker()|function|–|<p>*variant* **getBroker**(*in string* alias)</p><p>**alias**: The broker identification.<br>**returns**: broker variant containing the broker configuration.</p>|–|–|
|setEnable()|function|–|<p>*bool* **setEnable**(*in string* alias, *in bool* enable)</p><p>**alias**: The broker identification.<br>**enable**: The value to set the 'Enable' parameter.<br>**returns**: uint32\_t 0 if the enable parameter is set.</p>|–|–|
|ConnectionMessages|bool|RWP|If set to true, the log will include entries when clients connect and disconnect.|**default**: true|–|
|RunAsUser|string|RWP|User to which mosquitto will change if run as root. If run as a non-root user, this setting has no effect.|**default**: Device.Users.User.mosquitto-user.|–|
|BrokerNumberOfEntries|uint32|R||**Instance counter for**:|–|
|**MQTTBroker.Broker.{i}**|**Object**|**RWP**||**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Name|string|RWP|The textual name of the MQTT broker|**default**:|–|
|PID|uint32|R|The pid of the broker related process|**default**:|–|
|X\_PRPL-COM\_BrokerID|uint32|RWP|Identifier of which mosquitto broker this instance will be added as a Listener. If empty, it will be the single listener of a new broker.|**default**: 0|–|
|ConfFile|string|R|The path of the broker related config file|**default**:|–|
|AuthPlugin|string|RWP|Specify an external module to use for authentication and access control.|**default**:|–|
|Enable|bool|RWP|Allows to enable or disable the MQTT broker.|**default**: false|–|
|Status|string|R|Indicates the status of the MQTT broker.|**default**: Disabled|–|
|Port|uint32|RWP|Port used by the MQTT Broker.|**default**: 1883|–|
|Interface|string|RWP|Indicates the Interface. If an empty string is specified, the CPE MUST bind the MQTT broker to all available interface|**default**:|–|
|SocketDomain|string|RWP|Indicates the Interface. IP Protocol Version Available options are "ipv4", "ipv6" and "both".|**default**: ipv4|–|
|BridgeNumberOfEntries|uint32|R||**Instance counter for**:|–|
|X\_PRPL-COM\_UserNumberOfEntries|uint32|R||**Instance counter for**:|–|
|Username|string|RWP|User name used to authenticate the MQTT clients, which connect to the MQTT broker. Not Implemented|**default**:|–|
|Password|string|RWP|Password used used to authenticate the MQTT clients, which connect to the MQTT broker. Not Implemented|**default**:|–|
|RequireCertificate|bool|RWP|RequireCertificate forces the client to provide a valid certificate otherwise the network connection will not proceed.|**default**:|–|
|UseIdentityAsUsername|bool|RWP|Use the CN value from the client certificate as a username.|**default**:|–|
|CAFile|string|RWP|At least one of CAFile or CAPath must be provided to allow SSL support. Define the path to a file containing the PEM encoded CA certificates that are trusted.|**default**:|–|
|CAPath|string|RWP|At least one of CAFile or CAPath must be provided to allow SSL support. Define a directory that contains PEM encoded CA certificates that are trusted.|**default**:|–|
|CertFile|string|RWP|Path to the PEM encoded server certificate.|**default**:|–|
|Ciphers|string|RWP|The list of allowed ciphers, each separated with a colon. If empty, defaults to system ciphers (see DEFAULT\_CIPHER\_SUITE\_LIST).|**default**:|–|
|CrlFile|string|RWP|If you have RequireCertificate set to true, you can create a certificate revocation list file to revoke access to particular client certificates.|**default**:|–|
|KeyFile|string|RWP|Path to the PEM encoded keyfile.|**default**:|–|
|TlsEngine|bool|RWP|Use TLS Engine to handle the certificates|**default**:|–|
|**MQTTBroker.Broker.{i}.Bridge.{i}**|**Object**|**RWP**|**Configures MQTT bridges, which are used to communicate with other MQTT brokers.**|**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Name|string|RWP|The textual name of the MQTT bridge used for identification.|**default**:|–|
|Enable|bool|RWP|Allows to enable or disable the MQTT Bridge.|**default**: false|–|
|Status|string|R|Indicates the status of the MQTT bridge.|**default**: Disabled|–|
|ClientID|string|RWP|The MQTT client identifier used in the CONNECT message.|**default**:|–|
|Username|string|RWP|Username used to authenticate the MQTT broker when making a connection over the MQTT bridge|**default**:|–|
|Password|string|RWP|Password used to authenticate the MQTT broker when making a connection over the MQTT bridge|**default**:|–|
|ProtocolVersion|string|RWP|Specifies the MQTT protocol version used in MQTT bridge connection.|**default**: 5|–|
|CleanSession|bool|RWP|If this flag is set to True, the remote MQTT broker will delete all subscription information after a Disconnect.|**default**: true|–|
|KeepAliveTime|uint32|RWP|Keep Alive Time in seconds defines maximum wait time after which a message has to be sent to the remote MQTT broker|**default**: 60|–|
|ServerSelectionAlgorithm|string|RWP|The algorithm used to select a server entry from the Server table.|**default**: Priority|–|
|ServerNumberOfEntries|uint32|R||**Instance counter for**:|–|
|SubscriptionNumberOfEntries|uint32|R||**Instance counter for**:|–|
|**MQTTBroker.Broker.{i}.Bridge.{i}.Server.{i}**|**Object**|**RWP**|**List of Servers representing a MQTT bridge server to be used for a Bridge.**|**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Enable|bool|RWP|Allows to enable or disable this server.|**default**: false|–|
|Priority|uint32|RWP|The priority of this Server that is used by the Bridge when determining the Server to connect to.|**default**:|–|
|Weight|uint32|RWP|This parameter specifies a relative weight for entries with the same Priority.|**default**:|–|
|Address|string|RWP|The remote broker’s IP address or domain name.|**default**:|–|
|Port|uint32|RWP|The port used to connect to the remote server.|**default**: 1883|–|
|**MQTTBroker.Broker.{i}.Bridge.{i}.Subscription.{i}**|**Object**|**RWP**|**List of MQTT subscriptions handled over the bridge.**|**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Enable|bool|RWP|Setting Enable to true activates the handling of this subscription instance.|**default**: false|–|
|Status|string|R|Indicates the status of the Subscription.|**default**: Disabled|–|
|Topic|string|RWP|The subscribed topic|**default**:|–|
|Direction|string|RWP|The direction of the subscription.|**default**: out|–|
|QoS|uint32|RWP|The port used to connect to the remote server.|**default**: 0|–|
|LocalPrefix|string|RWP|The local prefix is used for remapping received topics to the local topics of the MQTT broker and to select the topics to be sent over bridge to the remote MQTT broker.|**default**:|–|
|RemotePrefix|string|RWP|The remote prefix is used for remapping topics to the remote MQTT broker topic lists.|**default**:|–|
|**MQTTBroker.Broker.{i}.X\_PRPL-COM\_User.{i}**|**Object**|**RWP**|**List of users allowed authenticate the MQTT clients, which connect to the MQTT broker.**|**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Username|string|RWP|User name used to authenticate the MQTT clients, which connect to the MQTT broker. If this parameter is an empty string no authentication is used.|**default**:|–|
|Password|string|RWP|Password used used to authenticate the MQTT clients, which connect to the MQTT broker.|**default**:|–|
|ACLNumberOfEntries|uint32|R||**Instance counter for**:|–|
|**MQTTBroker.Broker.{i}.X\_PRPL-COM\_User.{i}.ACL.{i}**|**Object**|**RWP**|**List of topics access configuration**|**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Topic|string|RWP|MQTT Topic|**default**:|–|
|AccessRights|string|RWP|Configure access rights on specific topic|**default**: read|–|
## <a name="tr181mqttbrokerbridge-low-levelapi"></a>**Low-Level API**
- N/A
## <a name="tr181mqttbrokerbridge-api"></a>**API**
- The Data model is defined: <https://usp-data-models.broadband-forum.org/tr-181-2-18-1-usp.html#D.Device:2.Device.MQTT.Broker.Bridge> .
## <a name="tr181mqttbrokerbridge-files"></a>**Files**
- See TR181-mqttbroker plugin
## <a name="tr181mqttbrokerbridge-firewall"></a>**Firewall**
- See TR181-mqttbroker plugin, no dedicated MQTT bridge is needed.
## <a name="tr181mqttbrokerbridge-dependantsanddependencies"></a>**Dependants and Dependencies**
### <a name="tr181mqttbrokerbridge-dependants"></a>**Dependants**
- See TR181-mqttbroker plugin
### <a name="tr181mqttbrokerbridge-dependencies"></a>**Dependencies**
- See TR181-mqttbroker plugin
## <a name="tr181mqttbrokerbridge-configuration"></a>**Configuration**
- On PRPL OS no default MQTT broker bridge configuration is available.
## <a name="tr181mqttbrokerbridge-backup/restore,upgrade,reset"></a>**Backup/Restore, Upgrade, Reset**
All parameters marked as %upc, %usersetting will be upgrade persistent
## <a name="tr181mqttbrokerbridge-webui"></a>**Web UI**
N/A
# <a name="tr181mqttbrokerbridge-considerations"></a>**Considerations**
## <a name="tr181mqttbrokerbridge-ipv6"></a>**IPv6**
MQTT Broker  bridges must work both for ipv4 and ipv6.
## <a name="tr181mqttbrokerbridge-packetacceleration"></a>**Packet Acceleration**
N/A
## <a name="tr181mqttbrokerbridge-memoryusage"></a>**Memory Usage**
Big configurations will impact memory usage.
## <a name="tr181mqttbrokerbridge-boottime"></a>**Boot Time**
Boot time impact should be rather limited, the mqttbroker process is only started when the configured interfaces are up (and the process is anyway started in background.)
## <a name="tr181mqttbrokerbridge-security"></a>**Security**
## <a name="tr181mqttbrokerbridge-remotemanagement"></a>**Remote Management**
Remote management can be done via the data model.
## <a name="tr181mqttbrokerbridge-operationalmonitoring"></a>**Operational Monitoring**
# <a name="tr181mqttbrokerbridge-quality"></a>**Quality**
## <a name="tr181mqttbrokerbridge-projectreferenceconfiguration"></a>**Project Reference Configuration**
## <a name="tr181mqttbrokerbridge-build-timechecks"></a>**Build-time Checks**
## <a name="tr181mqttbrokerbridge-run-timechecks"></a>**Run-time Checks**
## <a name="tr181mqttbrokerbridge-unittests"></a>**Unit Tests**
The code is covered by Unit tests.
## <a name="tr181mqttbrokerbridge-logginganddebugging"></a>**Logging and Debugging**
The SAH\_TRACE library is used to log the amx service.
## <a name="tr181mqttbrokerbridge-functionaltests"></a>**Functional Tests**
## <a name="tr181mqttbrokerbridge-citests"></a>**CI Tests**
## <a name="tr181mqttbrokerbridge-certification"></a>**Certification**
# <a name="tr181mqttbrokerbridge-designreviewdocumentation"></a>**Design Review Documentation**
