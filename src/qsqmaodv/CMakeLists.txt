build_lib(
  LIBNAME qsqmaodv
  SOURCE_FILES
    helper/qsqmaodv-helper.cc
    model/qsqmaodv-dpd.cc
    model/qsqmaodv-id-cache.cc
    model/qsqmaodv-neighbor.cc
    model/qsqmaodv-packet.cc
    model/qsqmaodv-routing-protocol.cc
    model/qsqmaodv-rqueue.cc
    model/qsqmaodv-rtable.cc
    model/qsqmaodv-qtable.cc
  HEADER_FILES
    helper/qsqmaodv-helper.h
    model/qsqmaodv-dpd.h
    model/qsqmaodv-id-cache.h
    model/qsqmaodv-neighbor.h
    model/qsqmaodv-packet.h
    model/qsqmaodv-routing-protocol.h
    model/qsqmaodv-rqueue.h
    model/qsqmaodv-rtable.h
    model/qsqmaodv-qtable.h
  LIBRARIES_TO_LINK ${libinternet}
                    ${libwifi}
                    ${libenergy}
)
