#curl -X PUT --digest -u admin:CenturiaUA -d "<SupplementLight><supplementLightMode>off</supplementLightMode></SupplementLight>" "http://192.168.1.12/ISAPI/Image/channels/1"
curl -X PUT --digest -u admin:CenturiaUA -d "<SupplementLight><supplementLightMode>irLight</supplementLightMode><irLightBrightness>0</irLightBrightness></SupplementLight>" "http://192.168.1.12/ISAPI/Image/channels/1"
