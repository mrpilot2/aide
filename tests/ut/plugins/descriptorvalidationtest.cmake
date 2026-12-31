# Checks which plugin.json files aide_add_plugin() refuses. Run with
#   cmake -DHELPERS=<AidePluginHelpers.cmake> -DWORK_DIR=<dir> -P <this file>
#
# Starts itself once per plugin.json with DESCRIPTOR_FILE set, because a refused
# one ends the script.
cmake_minimum_required(VERSION 3.26)

if(DEFINED DESCRIPTOR_FILE)
  include("${HELPERS}")
  _aide_read_plugin_descriptor("test" "${DESCRIPTOR_FILE}" descriptor id)
  string(JSON version GET "${descriptor}" version)
  message(STATUS "read ${id} ${version}")
  return()
endif()

# Fails unless reading <json> prints the text <expected>, and is an error if
# <result> is REFUSED.
function(check result json expected)
  set(project_version "4.5.6")
  if(ARGC GREATER 3)
    set(project_version "${ARGV3}")
  endif()
  set(file "${WORK_DIR}/plugin.json")
  file(WRITE "${file}" "${json}")
  execute_process(
    COMMAND
      ${CMAKE_COMMAND} -DHELPERS=${HELPERS} -DDESCRIPTOR_FILE=${file}
      -DPROJECT_VERSION=${project_version} -P
      ${CMAKE_CURRENT_FUNCTION_LIST_FILE}
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
  )
  if(exit_code EQUAL 0)
    set(actual ACCEPTED)
  else()
    set(actual REFUSED)
  endif()
  string(FIND "${output}" "${expected}" found)
  if(NOT actual STREQUAL result OR found EQUAL -1)
    message(
      SEND_ERROR
      "Expected ${result} with '${expected}' for\n${json}\nbut got ${actual}:\n"
      "${output}"
    )
  endif()
endfunction()

# Checks a descriptor whose field <field> is the JSON <value>.
function(check_field result field value expected)
  set(
    json
    [[{"id": "com.acme.a", "name": "A", "version": "1.2.3", "vendor": "Acme"}]]
  )
  string(JSON json SET "${json}" "${field}" "${value}")
  check(${result} "${json}" "${expected}")
endfunction()

set(minimal [[{"id": "com.acme.a", "name": "A", "vendor": "Acme"}]])
check(ACCEPTED "${minimal}" "read com.acme.a 4.5.6")
check(REFUSED "${minimal}" "PROJECT_VERSION" "4.5")
check(REFUSED "${minimal}" "\"version\" is missing" "")

check(REFUSED "{" "no JSON object")
check(REFUSED "[1]" "no JSON object")
check(REFUSED "{}" "\"id\" is missing")
check(REFUSED "{}" "\"name\" is missing")
check(REFUSED "{}" "\"vendor\" is missing")

foreach(
  field
  IN
  ITEMS
    id
    name
    version
    vendor
    description
    group
    projectUrl
    docsUrl
    helpBaseUrl
    copyright
    license
    name[de]
    description[pt_BR]
)
  check_field(REFUSED "${field}" "1" "\"${field}\" must be a text")
  check_field(REFUSED "${field}" "\" \"" "\"${field}\" must be a text")
endforeach()

check_field(ACCEPTED requiresRestart "true" "read")
check_field(ACCEPTED requiresRestart "false" "read")
check_field(REFUSED requiresRestart "\"yes\"" "\"requiresRestart\" must be true or false")

check_field(ACCEPTED id "\"3d.my_plug-in\"" "read 3d.my_plug-in 1.2.3")
foreach(
  id
  IN
  ITEMS myplugin com.Acme.a com..a .com.a com.a. "com.a b"
)
  check_field(REFUSED id "\"${id}\"" "\"id\" must be")
endforeach()
check_field(REFUSED id "\"aide.a\"" "reserved")
check_field(ACCEPTED id "\"aidetools.a\"" "read")

foreach(
  version
  IN
  ITEMS 1 1.2 1.2.3.4 1.2.3-beta v1.2.3 1.2.99999999999
)
  check_field(REFUSED version "\"${version}\"" "\"version\" must be")
endforeach()

check_field(ACCEPTED helpBaseUrl "\"https://help.acme.example/a\"" "read")
foreach(
  url
  IN
  ITEMS "https://help.acme.example/?a=b" "https://help.acme.example/a#b"
)
  check_field(REFUSED helpBaseUrl "\"${url}\"" "\"helpBaseUrl\" must be")
endforeach()

foreach(field IN ITEMS projectUrl docsUrl helpBaseUrl)
  foreach(url IN ITEMS "http://acme.example" "https://acme.example:8080/a%20b")
    check_field(ACCEPTED ${field} "\"${url}\"" "read")
  endforeach()
  if(NOT field STREQUAL "helpBaseUrl")
    foreach(
      url
      IN
      ITEMS "https://acme.example/a?b=c#d" "https://acme.example?a=[1]&b=(2)"
    )
      check_field(ACCEPTED ${field} "\"${url}\"" "read")
    endforeach()
  endif()
  # aIDE would ignore these at run time.
  foreach(
    url
    IN
    ITEMS
      "ftp://acme.example"
      "acme.example"
      "https://"
      "https://a b"
      "https://:80"
      "https://user@"
      "https://acme.example:abc"
      "https://acme.example:99999"
      "https://[abc"
      "https://acme.example/100%"
      "https://acme.example/%zz"
      "https://acme.example/a{b}"
  )
    check_field(REFUSED ${field} "\"${url}\"" "\"${field}\" must be")
  endforeach()
endforeach()

check_field(ACCEPTED name[de] "\"Ein A\"" "read")
check_field(ACCEPTED description[zh-Hans-CN] "\"A\"" "read")
foreach(
  field
  IN
  ITEMS name[] name[German] name[de description[DE] name[x][de]
)
  check_field(REFUSED "${field}" "\"A\"" "\"${field}\"")
endforeach()

check_field(
  ACCEPTED
  dependencies
  [=[[{"id": "com.acme.core", "version": "1.2.0", "optional": true}, {"id": "com.acme.b", "optional": false}]]=]
  "read"
)
check_field(ACCEPTED dependencies "[]" "read")
check_field(
  REFUSED
  dependencies
  [=[{"id": "com.acme.core"}]=]
  "\"dependencies\" must be an array"
)
check_field(REFUSED dependencies "\"com.acme.core\"" "must be an array")
check_field(REFUSED dependencies "[1]" "entry 0 must be an object")
check_field(REFUSED dependencies "[{}]" "entry 0: \"id\" is missing")
check_field(
  REFUSED
  dependencies
  [=[[{"id": "com.acme.b"}, {"id": "core"}]]=]
  "entry 1: \"id\" must be"
)
check_field(REFUSED dependencies [=[[{"id": 1}]]=] "\"id\" must be")
check_field(
  REFUSED
  dependencies
  [=[[{"id": "com.acme.a"}]]=]
  "can't depend on itself"
)
check_field(
  REFUSED
  dependencies
  [=[[{"id": "com.acme.b"}, {"id": "com.acme.b"}]]=]
  "com.acme.b is listed twice"
)
check_field(
  REFUSED
  dependencies
  [=[[{"id": "com.acme.b", "version": "1.2"}]]=]
  "\"version\" must be major.minor.patch"
)
check_field(
  REFUSED
  dependencies
  [=[[{"id": "com.acme.b", "optional": "yes"}]]=]
  "\"optional\" must be true or false"
)
check_field(
  REFUSED
  dependencies
  [=[[{"id": "com.acme.b", "min": "1.2.0"}]]=]
  "\"min\" is unknown"
)

foreach(field IN ITEMS icon Name vendor[de])
  check_field(REFUSED "${field}" "\"A\"" "\"${field}\" is unknown")
endforeach()
