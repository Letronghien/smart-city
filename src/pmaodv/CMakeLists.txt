build_lib(
  LIBNAME pmaodv
  SOURCE_FILES
    helper/pmaodv-helper.cc
    model/pmaodv-routing-protocol.cc
  HEADER_FILES
    helper/pmaodv-helper.h
    model/pmaodv-routing-protocol.h
  LIBRARIES_TO_LINK ${libinternet}
)
