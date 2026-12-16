# hd_collect_link_flags(<target> <out_var>)
#
# Flattens the transitive link interface of an (imported, static) target into a
# list of linker arguments (library files, -lfoo), in a valid static-link order
# (dependents first). Used to merge OpenCV and its 3rdparty libs into one archive.

function(_hd_visit item)
  # strip $<LINK_ONLY:...>; other generator expressions are not supported
  if(item MATCHES "^\\$<LINK_ONLY:(.*)>$")
    set(item "${CMAKE_MATCH_1}")
  endif()
  if(item STREQUAL "" OR item MATCHES "\\$<")
    return()
  endif()

  if(TARGET "${item}")
    get_property(seen GLOBAL PROPERTY _HD_SEEN)
    if("${item}" IN_LIST seen)
      return()
    endif()
    set_property(GLOBAL APPEND PROPERTY _HD_SEEN "${item}")

    get_target_property(deps "${item}" INTERFACE_LINK_LIBRARIES)
    if(deps)
      # visit siblings backwards: the final reversal restores the declared order,
      # which matters (e.g. "ippiw;ippicv": ippiw needs ippicv)
      list(REVERSE deps)
      foreach(d IN LISTS deps)
        _hd_visit("${d}")
      endforeach()
    endif()

    get_target_property(type "${item}" TYPE)
    if(NOT type STREQUAL "INTERFACE_LIBRARY")
      set(loc "")
      foreach(prop IMPORTED_LOCATION IMPORTED_LOCATION_RELEASE IMPORTED_LOCATION_NONE
                   IMPORTED_LOCATION_RELWITHDEBINFO IMPORTED_LOCATION_DEBUG)
        get_target_property(loc "${item}" ${prop})
        if(loc)
          break()
        endif()
      endforeach()
      if(loc)
        set_property(GLOBAL APPEND PROPERTY _HD_ACC "${loc}")
      else()
        message(WARNING "hd_collect_link_flags: no location for target ${item}")
      endif()
    endif()
  elseif(item MATCHES "^-")
    set_property(GLOBAL APPEND PROPERTY _HD_ACC "${item}")
  elseif(IS_ABSOLUTE "${item}")
    set_property(GLOBAL APPEND PROPERTY _HD_ACC "${item}")
  else()
    set_property(GLOBAL APPEND PROPERTY _HD_ACC "-l${item}")
  endif()
endfunction()

function(hd_collect_link_flags target out)
  set_property(GLOBAL PROPERTY _HD_SEEN "")
  set_property(GLOBAL PROPERTY _HD_ACC "")
  _hd_visit("${target}")
  get_property(acc GLOBAL PROPERTY _HD_ACC)
  # Post-order accumulation: reversing it puts dependents before dependencies.
  # A library listed by several modules must end up after ALL of them, i.e. we
  # keep its last position in the final order = its first one in post-order,
  # so de-duplicate before reversing.
  list(REMOVE_DUPLICATES acc)
  list(REVERSE acc)
  set(${out} "${acc}" PARENT_SCOPE)
endfunction()
