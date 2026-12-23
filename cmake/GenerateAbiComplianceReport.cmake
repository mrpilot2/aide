execute_process(
  COMMAND
    ${ABI_CHECKER} -l libAide -v1 ${LATEST_RELEASE_TAG} -old
    ${CMAKE_BINARY_DIR}/abibase/build/aide/abi_compliance_config.xml -v2
    ${GIT_HASH} -new ${CMAKE_BINARY_DIR}/aide/abi_compliance_config.xml
  WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
  COMMAND_ECHO STDOUT
  RESULT_VARIABLE res_var
)

if(NOT "${res_var}" STREQUAL "0")
  message(STATUS "ABI compliance checker returned with res_var='${res_var}'")

  if(NOT "${res_var}" STREQUAL "1")
    message(
      FATAL_ERROR
      "ABI compliance checker error ${res_var}. Status of Binary and Source compatibility cannot be checked from return-code. Fix ABI compliance checker error and try again."
    )
  else()
    message(
      STATUS
      "ABI compliance checker detected incompatibility. If any commit between ${GIT_HASH} (HEAD) and ${LATEST_RELEASE_TAG} is marked as breaking change, this is OK."
    )

    # No --ancestry-path: it drops all commits made before main was merged into
    # the branch, because they do not descend from the base commit.
    execute_process(
      COMMAND git rev-list ${LATEST_RELEASE_TAG}..${GIT_HASH}
      OUTPUT_VARIABLE GIT_HASHES_TO_BE_CHECKED
    )
    string(
      REPLACE "\n"
      ";"
      GIT_HASHES_TO_BE_CHECKED
      ${GIT_HASHES_TO_BE_CHECKED}
    )
    set(found_breaking_change FALSE)
    foreach(git_hash ${GIT_HASHES_TO_BE_CHECKED})
      message(
        STATUS
        "Checking if commit ${git_hash} is marked as breaking change."
      )

      # The raw message, so that ^ anchors at the subject line, not at the
      # "commit <hash>" header that git show prints.
      execute_process(
        COMMAND git log -1 --format=%B ${git_hash}
        OUTPUT_VARIABLE COMMIT_MESSAGE
      )

      message(STATUS "Found commit message ${COMMIT_MESSAGE}")

      string(STRIP "${COMMIT_MESSAGE}" COMMIT_MESSAGE)

      if(
        "${COMMIT_MESSAGE}" MATCHES "(^|\n)BREAKING[ -]CHANGE:"
        OR "${COMMIT_MESSAGE}" MATCHES "^[a-z]+(\\([^)]*\\))?!:"
      )
        message(
          STATUS
          "Commit ${git_hash} is marked as breaking change. Major version will be increased in next release. All OK"
        )
        set(found_breaking_change TRUE)
        break()
      endif()
    endforeach()

    if(NOT found_breaking_change)
      message(
        FATAL_ERROR
        "ABI compliance checker detected incompatibility but no commit is marked as breaking change. Find the breaking change and mark the commit as such to make this check pass."
      )
    endif()
  endif()
else()
  message(
    STATUS
    "Generating ABI compliance report finished without any error. Binary and Source compatibility is given."
  )
endif()
