target_sources(app PRIVATE
    Codec.cpp
    Crc.cpp
    Message.cpp
    Parser.cpp
    Serializer.cpp
    Transport.cpp
    Types/Status.cpp
    Types/Time.cpp
    Types/ListEntry.cpp
    Types/Value.cpp
    Messages/PublicOpenReq.cpp
    Messages/PublicOpenRes.cpp
    Messages/PublicClose.cpp
    Messages/GetListReq.cpp
    Messages/GetListRes.cpp
)
