# **TR181-MQTT Broker Service**
[Requirements](#tr181-mqttbrokerservice-requirements) 

[Introduction and High-Level Description](#tr181-mqttbrokerservice-introductionandhigh-leveldescription)

[Use Case Definition](#tr181-mqttbrokerservice-usecasedefinition)

[References](#tr181-mqttbrokerservice-references)

[Architecture](#tr181-mqttbrokerservice-architecture)

[Implementation](#tr181-mqttbrokerservice-implementation) 

[Low Level Architecture](#tr181-mqttbrokerservice-lowlevelarchitecture) 

[MQTT Broker](#tr181-mqttbrokerservice-mqttbroker)

[Single process versus multiple broker processes.](#tr181-mqttbrokerservice-singleprocessversusmultiplebrokerprocesses.)

[Security of MQTT topics](#tr181-mqttbrokerservice-securityofmqtttopics)

[MQTT Broker Status](#tr181-mqttbrokerservice-mqttbrokerstatus)

[mod_dmext](#tr181-mqttbrokerservice-mod_dmext)

[mod_pcm_svc](#tr181-mqttbrokerservice-mod_pcm_svc)

[(lib)netmodel](#tr181-mqttbrokerservice-\(lib\)netmodel)

[firewall (mod-fw-amx)](#tr181-mqttbrokerservice-firewall\(mod-fw-amx\))

[MQTT Broker Stats](#tr181-mqttbrokerservice-mqttbrokerstats)

[Data Model](#tr181-mqttbrokerservice-datamodel)

[Low-Level API](#tr181-mqttbrokerservice-low-levelapi)

[API](#tr181-mqttbrokerservice-api)

[Files](#tr181-mqttbrokerservice-files)

[Firewall](#tr181-mqttbrokerservice-firewall)

[Dependants and Dependencies](#tr181-mqttbrokerservice-dependantsanddependencies) 

[Dependants](#tr181-mqttbrokerservice-dependants)

[Dependencies](#tr181-mqttbrokerservice-dependencies)

[Configuration](#tr181-mqttbrokerservice-configuration)

[Backup/Restore, Upgrade, Reset](#tr181-mqttbrokerservice-backup/restore,upgrade,reset)

[Web UI](#tr181-mqttbrokerservice-webui)

[Considerations](#tr181-mqttbrokerservice-considerations) 

[IPv6](#tr181-mqttbrokerservice-ipv6)

[Packet Acceleration](#tr181-mqttbrokerservice-packetacceleration)

[Memory Usage](#tr181-mqttbrokerservice-memoryusage)

[Boot Time](#tr181-mqttbrokerservice-boottime)

[Security](#tr181-mqttbrokerservice-security)

[Remote Management](#tr181-mqttbrokerservice-remotemanagement)

[Operational Monitoring](#tr181-mqttbrokerservice-operationalmonitoring)

[Quality](#tr181-mqttbrokerservice-quality) 

[Project Reference Configuration](#tr181-mqttbrokerservice-projectreferenceconfiguration)

[Build-time Checks](#tr181-mqttbrokerservice-build-timechecks)

[Run-time Checks](#tr181-mqttbrokerservice-run-timechecks)

[Unit Tests](#tr181-mqttbrokerservice-unittests)

[Logging and Debugging](#tr181-mqttbrokerservice-logginganddebugging)

[Functional Tests](#tr181-mqttbrokerservice-functionaltests)

[CI Tests](#tr181-mqttbrokerservice-citests)

[Certification](#tr181-mqttbrokerservice-certification)

[Design Review Documentation](#tr181-mqttbrokerservice-designreviewdocumentation)
# <a name="tr181-mqttbrokerservice-requirements"></a>**Requirements**
## <a name="tr181-mqttbrokerservice-introductionandhigh-leveldescription"></a>**Introduction and High-Level Description**
An MQTT broker service will be available on the prplOS, exposed using the TR181 MQTT broker data model.

The MQTT broker is a micro-service using ambiorix framework and exposing it's HL API on the provided bus system.

The MQTT broker(s) can be used by MQTT clients on the device itself or by MQTT clients which are connected to the (LAN) network.

The service is highly configurable and relies on the opensource (lib)mosquitto implementation.
## <a name="tr181-mqttbrokerservice-usecasedefinition"></a>**Use Case Definition[](https://prplfoundationcloud.atlassian.net/issues/?jql=key%20in%20\(%22PCF-1061%22\))**
<https://prplfoundationcloud.atlassian.net/issues/?jql=key%20in%20(%22PCF-1061%22)> 

Here are the main use cases:

- It must be possible to install one or more brokers on the HGW.
  - A broker configuration can be pre-configured or dynamically added and removed.
  - All broker configurations must be applied independently from each other.
- The broker configuration must be reboot and upgrade persistent.
- A local MQTT Client must be able to connect to the (local) broker.
  - The local broker must support connection from 'remote' (LAN) clients.
- The broker instance will automatically open the firewall for the port(s) and the interface(s) it listens to.
- A single broker instance can result in a single MQTT broker process, or if requested, one MQTT broker process can use different 'interface listeners'.
- It must be possible to configure a list of user/password combinations for a broker configuration.
  - Today Tr181 MQTT broker data model is limited to only one user, which is not sufficient for customer use cases.
- The MQTT broker will allow two authentication possibilities:
  - Username/Password authentication,
  - Certificate based authentication.
- The MQTT broker itself can be configured with a server certificate and corresponding private key.
## <a name="tr181-mqttbrokerservice-references"></a>**References**
- MQTT 5.0 specifications: <https://docs.oasis-open.org/mqtt/mqtt/v5.0/mqtt-v5.0.html>
- Libmosquitto API documentation : <https://mosquitto.org/api/files/mosquitto-h.html>
- [TR-181 Device.MQTT.Broker.](https://usp-data-models.broadband-forum.org/tr-181-2-18-1-usp.html#D.Device:2.Device.MQTT.Broker.)
# <a name="tr181-mqttbrokerservice-architecture"></a>**Architecture**
![image](doc/image/arch.png) 

A broker can be used internally on prplOS or can be contacted from within the network, based on its configuration.
# <a name="tr181-mqttbrokerservice-implementation"></a>**Implementation**
## <a name="tr181-mqttbrokerservice-lowlevelarchitecture"></a>**Low Level Architecture**
![image](doc/image/ll_arch.png) 
### <a name="tr181-mqttbrokerservice-mqttbroker"></a>**MQTT Broker**
This is the main service which exposes the MQTT broker functionality in the data model.

The amx plugin is a front-end for the open source MQTT broker application. (provided by libmosquitto) <https://mosquitto.org/>

A number of Vendor Extensions are added to fulfil customer requirements:

- Support authentication using certificates
- Multi-user support. Today this is not supported in the tr181 specification.
  - A vendor extension data model is added to support a list of users: MQTTBroker.Broker.1.X\_PRPL-COM\_User.[]
  - "mosquitto\_passwd" is used to configure username/password configurations for the mosquitto broker.
  - These Users are not mapped (today) in Device
  - .Users.

MQTT broker users are handled the 'mosquitto way'. A dedicated tool to generate a username password combination is used. These users are not in TR181 User management. (Device.Users.User.)
### <a name="tr181-mqttbrokerservice-singleprocessversusmultiplebrokerprocesses."></a>**Single process versus multiple broker processes.**
It is possible to link a single data model instance with a single MQTT Broker process, but for some use cases, it must be possible to add different listener interfaces for a single broker process. This use case is not well supported by TR181 and therefore made possible by using a Vendor extension parameter.

- MQTTBroker.Broker.2.X\_PRPL-COM\_BrokerID
- If the brokerID is equal to another brokerID in the list, only one process will be used, if it is different, new process will be spawned.
- This parameter is introduced to circumvent a limitation in TR181: (i.e. it is not possible to bind a MQTT broker process to multiple interfaces, multiple ports)
### <a name="tr181-mqttbrokerservice-securityofmqtttopics"></a>**Security of MQTT topics**
For security purposes, it must be possible to run the broker as non-root process. This is done by reducing capabilities of the amxrt process.

- If you want to run mosquitto broker as a non-root user, the user needs to be available in Device.Users.User (as a linux user)

The Mosquitto ACL file can be created based on the existence of instances **MQTTBroker.Broker.{i}.X\_PRPL-COM\_Users.{i}.ACL.{i}**.

When you set a topic and access rights for a user, it:

- **read**: Allows the user to subscribe and read messages from the specified topic.
- **write**: Allows the user to publish messages to the specified topic.
- **readwrite**: Allows the user to both read from and publish to the specified topic.
- **deny**: Explicitly denies any access (both read and write) to the specified topic for the user.

The ACL file is generated with all topics and access rights for all users configured within a listener or broker.
### <a name="tr181-mqttbrokerservice-mqttbrokerstatus"></a>**MQTT Broker Status**
The TR181-mqttbroker services updates the Status information parameter by parsing the output of the child MQTT broker process.

A possible improvement might be to add a (u)bus interface to the child MQTT broker process to query more precise status.
### <a name="tr181-mqttbrokerservice-mod_dmext"></a>**mod\_dmext**
mod\_dmext is used to implement some more advanced data model validators.
### <a name="tr181-mqttbrokerservice-mod_pcm_svc"></a>**mod\_pcm\_svc**
mod\_pcm\_svc is used to ensure upgrade persistence. It will automatically register the MQTT broker with the PersistentConfiguration manager and provide export and import functionality.

All parameters which are marked with %upc or %usersetting will be taken into account for upgrade persistence.
### <a name="tr181-mqttbrokerservice-(lib)netmodel"></a>**(lib)netmodel**
NetModel is used to subscribe to Interface changes: I.e. the MQTT broker will only be started if the interface(s) on which the broker is active, is up.
### <a name="tr181-mqttbrokerservice-firewall(mod-fw-amx)"></a>**firewall (mod-fw-amx)**
An MQTT broker needs a listening port (and interface) As the firewall is configured “closed” by default (INPUT policy is DROP), the MQTT broker instance must open the firewall to allow the broker to receive packets on the configured interface/port(s).

mod-fw-amx provides the Device.Firewall.setService() API to do so efficiently.
### <a name="tr181-mqttbrokerservice-mqttbrokerstats"></a>**MQTT Broker Stats**
Broker statistics is currently unsupported by the plugin.
## <a name="tr181-mqttbrokerservice-datamodel"></a>**Data Model**
|Name|Type|W/P/V|Description|Legal Values/Default|Action on Add/Delete/Modify|
| :- | :- | :- | :- | :- | :- |
|**MQTTBroker**|**Object**|**RP**|**MQTTBroker Contains a list of configured MQTT brokers.**|**–**||
|addBroker()|function|–|<p>*bool* **addBroker**(*in string* alias, *in variant* broker)</p><p>**alias**: The broker identification.<br>**broker**: The broker configuration<br>**returns**: uint32\_t 0 if the broker is added.</p>|–|–|
|deleteBroker()|function|–|<p>*bool* **deleteBroker**(*in string* alias)</p><p>**alias**: The broker identification.<br>**returns**: uint32\_t 0 if the broker is added.</p>|–|–|
|getBroker()|function|–|<p>*variant* **getBroker**(*in string* alias)</p><p>**alias**: The broker identification.<br>**returns**: broker variant containing the broker configuration.</p>|–|–|
|setEnable()|function|–|<p>*bool* **setEnable**(*in string* alias, *in bool* enable)</p><p>**alias**: The broker identification.<br>**enable**: The value to set the 'Enable' parameter.<br>**returns**: uint32\_t 0 if the enable parameter is set.</p>|–|–|
|ConnectionMessages|bool|RWP|If set to true, the log will include entries when clients connect and disconnect.|**default**: true|–|
|LogDest|string|RWP|Mosquitto setting to send log messages to a particular destination. Possible destinations are: stdout, stderr, syslog, topic, file, dlt|**default**: syslog|–|
|LogType|string|RWP|Mosquitto types of messages to log. Possible options are: "none", "debug", "error", "warning", "notice", "information", "subscribe", "unsubscribe", "websockets" and "all".|**default**: error|–|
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
|X\_PRPL-COM\_UserNumberOfEntries|uint32|R||**Instance counter for**:|–|
|Username|string|RWP|User name used to authenticate the MQTT clients, which connect to the MQTT broker. Not Implemented|**default**:|–|
|Password|string|RWP|Password used used to authenticate the MQTT clients, which connect to the MQTT broker. Not Implemented|**default**:|–|
|*RequireCertificate*|bool|RWP|RequireCertificate forces the client to provide a valid certificate otherwise the network connection will not proceed.|**default**:|–|
|*UseIdentityAsUsername*|bool|RWP|Use the CN value from the client certificate as a username.|**default**:|–|
|*CAFile*|string|RWP|At least one of CAFile or CAPath must be provided to allow SSL support. Define the path to a file containing the PEM encoded CA certificates that are trusted.|**default**:|–|
|*CAPath*|string|RWP|At least one of CAFile or CAPath must be provided to allow SSL support. Define a directory that contains PEM encoded CA certificates that are trusted.|**default**:|–|
|*CertFile*|string|RWP|Path to the PEM encoded server certificate.|**default**:|–|
|*Ciphers*|string|RWP|The list of allowed ciphers, each separated with a colon. If empty, defaults to system ciphers (see DEFAULT\_CIPHER\_SUITE\_LIST).|**default**:|–|
|*CrlFile*|string|RWP|If you have RequireCertificate set to true, you can create a certificate revocation list file to revoke access to particular client certificates.|**default**:|–|
|*KeyFile*|string|RWP|Path to the PEM encoded keyfile.|**default**:|–|
|*TlsEngine*|bool|RWP|Use TLS Engine to handle the certificates|**default**:|–|
|**MQTTBroker.Broker.{i}.X\_PRPL-COM\_User.{i}**|**Object**|**RWP**|**List of users allowed authenticate the MQTT clients, which connect to the MQTT broker.**|**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Username|string|RWP|User name used to authenticate the MQTT clients, which connect to the MQTT broker. If this parameter is an empty string no authentication is used.|**default**:|–|
|Password|string|RWP|Password used used to authenticate the MQTT clients, which connect to the MQTT broker.|**default**:|–|
|ACLNumberOfEntries|uint32|R||**Instance counter for**:|–|
|**MQTTBroker.Broker.{i}.X\_PRPL-COM\_User.{i}.ACL.{i}**|**Object**|**RWP**|**List of topics access configuration**|**–**||
|Alias|string|RWP|A non-volatile unique key used to reference this instance.|**default**:|–|
|Topic|string|RWP|MQTT Topic|**default**:|–|
|AccessRights|string|RWP|Configure access rights on specific topic|**default**: read|–|
## <a name="tr181-mqttbrokerservice-low-levelapi"></a>**Low-Level API**
N/A
## <a name="tr181-mqttbrokerservice-api"></a>**API**
The standard TR181 Data model API as defined in <https://usp-data-models.broadband-forum.org/tr-181-2-18-1-usp.html#D.Device:2.Device.MQTT.Broker.> is used here.
## <a name="tr181-mqttbrokerservice-files"></a>**Files**
Basic .so files and odl definitions, defaults files are located under /usr/lib/amx/tr181-mqttbroker/

The saved configuration is stored under /etc/config/tr181-mqttbroker/

The Persistent configuration of MQTTBroker is stored in the file: /cfg/pcm/tr181-mqttbroker\_MQTTBroker.json

Mosquitto installs a few (helper) tools and libraries

- mosquitto, mosquitto\_passwd,  mosquitto\_rr, mosquitto\_ctrl, mosquitto\_pub, mosquitto\_sub
- ./usr/lib/libmosquitto.so.1

The Mosquitto users are stored in a dedicated passwd file: mosquitto.pass

The start up script is installed here : /etc/init.d/tr181-mqttbroker
## <a name="tr181-mqttbrokerservice-firewall"></a>**Firewall**
- The MQTT broker service will open the firewall on the port(s) and the interface(s) it is configured to using the SetService API in the tr181 firewall plugin.
## <a name="tr181-mqttbrokerservice-dependantsanddependencies"></a>**Dependants and Dependencies**
### <a name="tr181-mqttbrokerservice-dependants"></a>**Dependants**
- Tr181-firewall
- mod\_dmext
- netmodel
### <a name="tr181-mqttbrokerservice-dependencies"></a>**Dependencies**
TR181-mqttbroker depends on the mosquitto broker implementation.
## <a name="tr181-mqttbrokerservice-configuration"></a>**Configuration**
By default, no MQTT broker instance is configured for prplOS.
## <a name="tr181-mqttbrokerservice-backup/restore,upgrade,reset"></a>**Backup/Restore, Upgrade, Reset**
All Parameters marked with %upc or %usersetting will be upgrade persistent.

All parameters marked with the %persistent flag will be reboot persistent.
## <a name="tr181-mqttbrokerservice-webui"></a>**Web UI**
N/A
# <a name="tr181-mqttbrokerservice-considerations"></a>**Considerations**
## <a name="tr181-mqttbrokerservice-ipv6"></a>**IPv6**
The MQTT broker works for both IPv4 as on IPv6.
## <a name="tr181-mqttbrokerservice-packetacceleration"></a>**Packet Acceleration**
N/A
## <a name="tr181-mqttbrokerservice-memoryusage"></a>**Memory Usage**
The Memory usage will be proportionally dependent on the number of MQTT broker instances(processes) started.
## <a name="tr181-mqttbrokerservice-boottime"></a>**Boot Time**
The Boot time will be proportionally dependent on the number of MQTT broker instances(processes) started.

As they started in background and asynchronously, it should not have a big impact on overall startup time.
## <a name="tr181-mqttbrokerservice-security"></a>**Security**
- The MQTT broker can be started as a non-root user.
- Certificate and username/password based authentication is supported.
- mosquitto.pass contains password hashes.
- MQTT’s ACL system is supported.
- Mosquitto performs SO\_BINDTO\_DEVICE to the interface on which each listener is configured.
- There is currently no way to configure on which IPv4 and IPv6 addresses it must listen; it listens on all IP addresses under the Device.IP. interface. However, firewall rules and interface binding protect from e.g. an IPv6 GUA listening on the LAN interface from being reached from a WAN interface.
## <a name="tr181-mqttbrokerservice-remotemanagement"></a>**Remote Management**
- TR181 MQTT broker can be configured using the TR181 Data model.
- This can be used by
  - tr69
  - tr369
  - UI.
## <a name="tr181-mqttbrokerservice-operationalmonitoring"></a>**Operational Monitoring**
Syslog and /var/log/messages can be used to monitor the service.
# <a name="tr181-mqttbrokerservice-quality"></a>**Quality**
## <a name="tr181-mqttbrokerservice-projectreferenceconfiguration"></a>**Project Reference Configuration**
## <a name="tr181-mqttbrokerservice-build-timechecks"></a>**Build-time Checks**
## <a name="tr181-mqttbrokerservice-run-timechecks"></a>**Run-time Checks**
## <a name="tr181-mqttbrokerservice-unittests"></a>**Unit Tests**
- The component has unit tests coverage
## <a name="tr181-mqttbrokerservice-logginganddebugging"></a>**Logging and Debugging**
- A Trace library is used and can be configured to allow more debug logs to be activated.
## <a name="tr181-mqttbrokerservice-functionaltests"></a>**Functional Tests**
## <a name="tr181-mqttbrokerservice-citests"></a>**CI Tests**
## <a name="tr181-mqttbrokerservice-certification"></a>**Certification**
# <a name="tr181-mqttbrokerservice-designreviewdocumentation"></a>**Design Review Documentation**
