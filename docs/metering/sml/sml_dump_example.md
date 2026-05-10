1b 1b 1b 1b <esc_sequence>

01 01 01 01 <start>

76 <SML_Message>
  05 0e 6e b5 ad <transactionId|Octet String>
  62 00 <groupNo|Unsigned8>
  62 00 <abortOnError|Unsigned8>
  72 <messageBody|SML_MessageBody|list_of_2>
    63 01 01 <messageType|SML_PublicOpen.Res>
    76 <list_of_6>
      01 <codepage> optional - absent
      07 ff ff ff ff ff ff <clientId>
      05 04 cf 91 e5 <reqFileId>
      0b 0a 01 45 46 52 23 03 e0 73 31 <serverId>
      72 62 01 65 04 d0 9e ad <refTime|SML_Time|secIndex|Unsigned32>
      01 <smlVersion>
  63 e7 85 <crc|Unsigned16>
  00 <EndOfSmlMsg>

76 <SML_Message>
  05 0e 6e b5 ae <transactionId|Octet String>
  62 00 <groupNo|Unsigned8>
  62 00 <abortOnError|Unsigned8>
  72 <messageBody|SML_MessageBody|list_of_2>
    63 07 01 <messageType|SML_GetList.Res>
    77 <list_of_7>
      07 ff ff ff ff ff ff <clientId|Octet String>
      0b 0a 01 45 46 52 23 03 e0 73 31 <serverId|Octet String>
      07 01 00 62 0a ff ff <listName|Octet String>
      72 62 01 65 04 d0 9e ad <actSensorTime|SML_Time|secIndex|Unsigned32>
      78 <valList|SML_List>
        77 <valListEntry|SML_ListEntry>
          07 01 00 60 32 01 01 <objName|Octet String>
          01 <status|SML_Status> optional - absent
          01 <valTime|SML_Time> optional - absent
          01 <unit|SML_Unit> optional - absent
          01 <scaler|Integer8> optional - absent
          04 45 46 52 <value|Octet String>
          01 <valueSignature|SML_Signature> optional - absent  
        77 <valListEntry|SML_ListEntry>
          07 01 00 60 01 00 ff <objName|Octet String>
          01 <status|SML_Status> optional - absent
          01 <valTime|SML_Time> optional - absent
          01 <unit|SML_Unit> optional - absent
          01 <scaler|Integer8> optional - absent
          0b 0a 01 45 46 52 23 03 e0 73 31 <value|Octet String>
          01 <valueSignature|SML_Signature> optional - absent  
        77 <valListEntry|SML_ListEntry>
          07 01 00 01 08 00 ff <objName|Octet String>
          64 1c 39 04 <status>
          72 62 01 65 04 d0 9e ad <valTime|SML_Time>
          62 1e <unit|SML_Unit|Unsigned8>
          52 ff <scalar|Integer8>
          65 02 29 69 da <value|Unsigned32>
          01 <valueSignature|SML_Signature> optional - absent  
        77 
          07 01 00 02 08 00 ff 
          01 
          72 62 01 65 04 d0 9e ad 
          62 1e 
          52 ff 
          65 04 07 02 52 
          01 
        77
          07 01 00 00 02 00 00 
          01 
          01 
          01 
          01 
          06 30 31 2e 30 33 
          01 
        77 
          07 01 00 60 5a 02 01 
          01 
          01 
          01 
          01 
          05 46 35 34 42 
          01 
        77 
          07 01 00 61 61 00 00 
          01 
          01 
          01 
          01
          03 00 00 
          01 
        77 
          07 01 00 60 32 01 04 
          01 
          01 
          01 
          01
          09 50 31 2e 30 31 2e 30 32 
          01 
    01 <listSignature>
    01 <actGatewayTime>
  63 21 c5 <crc|Unsigned16>
  00 <EndOfSmlMsg>

76 <SML_Message>
  05 0e 6e b5 af <transactionId|Octet String>
  62 00 <groupNo|Unsigned8>
  62 00 <abortOnError|Unsigned8>
  72 <messageBody|SML_MessageBody|list_of_2>
    63 02 01 <messageType|SML_PublicClose.Res>
    71 <messageBody|SML_MessageBody|list_of_1>
      01
  63 34 63 <crc|Unsigned16>
  00 <EndOfSmlMsg>

1b 1b 1b 1b <esc_sequence>

1a 00 3f 6d <end_crc>