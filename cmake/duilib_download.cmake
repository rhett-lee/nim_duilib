# 下载工具函数（脚本模式可用）
#
# 语义：
#   - 优先 curl（支持断点续传）；没有 curl 时用 wget（--start-pos 续传）；
#     两者都没有时退回 file(DOWNLOAD)（不支持续传）；
#   - 统一重试参数：DUILIB_DOWNLOAD_RETRIES / DUILIB_DOWNLOAD_RETRY_DELAY，
#     来源于 cmake/third_party_versions.json 的 retry 段（0 = 无限重试）；
#   - 重试间隔固定为 DUILIB_DOWNLOAD_RETRY_DELAY（默认 20 秒）；
#   - 完整性校验由调用方负责（SHA1 / sha256 不匹配时删除缓存并重新下载，最多 3 次）。

include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/duilib_i18n.cmake")

function(_duilib_sleep seconds)
    if(seconds GREATER 0)
        execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep "${seconds}")
    endif()
endfunction()

# 读取统一的重试参数（空值按默认：无限重试 / 20 秒）
function(_duilib_retry_settings out_max out_delay)
    set(_max "${DUILIB_DOWNLOAD_RETRIES}")
    if("${_max}" STREQUAL "")
        set(_max 0)
    endif()
    set(_delay "${DUILIB_DOWNLOAD_RETRY_DELAY}")
    if("${_delay}" STREQUAL "")
        set(_delay 20)
    endif()
    set(${out_max} "${_max}" PARENT_SCOPE)
    set(${out_delay} "${_delay}" PARENT_SCOPE)
endfunction()

# duilib_run_with_retry(<out_ok> <what> <command...>)
# 用统一的重试参数执行外部命令（git clone/fetch 等网络操作）。
# 成功时 out_ok=TRUE；达到最大次数仍失败时 out_ok=FALSE（由调用方决定如何报错）。
function(duilib_run_with_retry out_ok what)
    _duilib_retry_settings(_max _delay)
    set(_attempt 1)
    while(TRUE)
        execute_process(COMMAND ${ARGN} RESULT_VARIABLE _rc)
        if(_rc EQUAL 0)
            set(${out_ok} TRUE PARENT_SCOPE)
            return()
        endif()
        if(_max GREATER 0 AND _attempt GREATER_EQUAL _max)
            set(${out_ok} FALSE PARENT_SCOPE)
            return()
        endif()
        duilib_tf(_duilib_retry_line "deps.retry"
                  "what=${what}" "attempt=${_attempt}" "delay=${_delay}")
        message(STATUS "${_duilib_retry_line}")
        _duilib_sleep("${_delay}")
        math(EXPR _attempt "${_attempt} + 1")
    endwhile()
endfunction()

# 返回 curl 路径（可为空）
function(_duilib_find_curl out_var)
    find_program(_duilib_curl curl)
    set(${out_var} "${_duilib_curl}" PARENT_SCOPE)
endfunction()

# 返回 wget 路径（可为空）
function(_duilib_find_wget out_var)
    find_program(_duilib_wget wget)
    set(${out_var} "${_duilib_wget}" PARENT_SCOPE)
endfunction()

# wget 单次尝试。wget 的 -O 会立即截断目标文件，不能与 -c 组合做续传；这里用
# --start-pos 指定起始偏移下载剩余部分，再追加到目标文件。下载中途被中断时，
# 已写入剩余文件的部分仍是目标文件的有效后缀，同样先合并，保住续传进度。
function(_duilib_wget_fetch wget url dest timeout out_rc)
    set(_rest "${dest}.rest")
    set(_offset 0)
    if(EXISTS "${dest}")
        file(SIZE "${dest}" _offset)
    endif()
    file(REMOVE "${_rest}")
    execute_process(
        COMMAND "${wget}" --no-verbose --tries=1 --timeout="${timeout}"
                "--start-pos=${_offset}" "--output-document=${_rest}" "${url}"
        RESULT_VARIABLE _rc)
    set(_rest_size 0)
    if(EXISTS "${_rest}")
        file(SIZE "${_rest}" _rest_size)
    endif()
    if(_rest_size GREATER 0)
        if(EXISTS "${dest}")
            execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${dest}" "${_rest}"
                            OUTPUT_FILE "${dest}.merged"
                            RESULT_VARIABLE _merge_rc)
            if(_merge_rc EQUAL 0)
                file(RENAME "${dest}.merged" "${dest}")
            else()
                # 合并失败时保留原目标文件，避免用半截结果覆盖已有进度
                file(REMOVE "${dest}.merged")
            endif()
        else()
            file(RENAME "${_rest}" "${dest}")
        endif()
        file(REMOVE "${_rest}")
    endif()
    set(${out_rc} "${_rc}" PARENT_SCOPE)
endfunction()

# 执行一次下载尝试（curl > wget > file(DOWNLOAD)），结果写入 out_rc。
# curl 与 wget 支持断点续传；file(DOWNLOAD) 不支持续传，因此用 INACTIVITY_TIMEOUT
# 限制“长时间收不到数据”，不能用 TIMEOUT —— 那是整个下载的总时长上限，会把
# 几十秒以上的大文件下载（例如 300 MB 级的 CEF 包）直接中断。
function(_duilib_download_once url dest connect_timeout out_rc)
    _duilib_find_curl(_curl)
    if(_curl)
        # 连接建立后若长时间低速传输则中断本次尝试，避免无限重试下永久挂起
        execute_process(
            COMMAND "${_curl}" -fL --continue-at - --connect-timeout "${connect_timeout}"
                    --speed-limit 100 --speed-time 120
                    -o "${dest}" "${url}"
            RESULT_VARIABLE _rc)
    else()
        _duilib_find_wget(_wget)
        if(_wget)
            _duilib_wget_fetch("${_wget}" "${url}" "${dest}" "${connect_timeout}" _rc)
        else()
            file(DOWNLOAD "${url}" "${dest}"
                 STATUS _status
                 INACTIVITY_TIMEOUT "${connect_timeout}"
                 TLS_VERIFY ON)
            list(GET _status 0 _rc)
        endif()
    endif()
    set(${out_rc} "${_rc}" PARENT_SCOPE)
endfunction()

# duilib_download_file(<url> <dest> [<logical-name>])
# 失败时直接 FATAL_ERROR。
function(duilib_download_file url dest)
    set(_name "${url}")
    if(ARGC GREATER 2)
        set(_name "${ARGV2}")
    endif()
    get_filename_component(_dest_dir "${dest}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dest_dir}")

    _duilib_retry_settings(_max_attempts _delay)
    set(_connect_timeout "${DUILIB_DOWNLOAD_CONNECT_TIMEOUT}")
    if("${_connect_timeout}" STREQUAL "")
        set(_connect_timeout 30)
    endif()

    set(_stalled 0)
    set(_attempt 1)
    while(TRUE)
        # 记录尝试前的文件大小，用于判断这次尝试有没有任何进展
        set(_size_before 0)
        if(EXISTS "${dest}")
            file(SIZE "${dest}" _size_before)
        endif()
        _duilib_download_once("${url}" "${dest}" "${_connect_timeout}" _rc)
        if(_rc EQUAL 0 AND EXISTS "${dest}" AND NOT "${dest}" STREQUAL "")
            file(SIZE "${dest}" _size)
            if(_size GREATER 0)
                duilib_tf(_duilib_downloaded_line "deps.downloaded" "name=${_name}")
                message(STATUS "${_duilib_downloaded_line}")
                return()
            endif()
        endif()
        # 连续两次毫无进展说明半成品无法续传（远端不支持 Range，或本地文件已损坏），
        # 删除后从零开始，避免无限重试却永远下载不完。
        set(_size_after 0)
        if(EXISTS "${dest}")
            file(SIZE "${dest}" _size_after)
        endif()
        if(_size_after GREATER _size_before)
            set(_stalled 0)
        else()
            math(EXPR _stalled "${_stalled} + 1")
            if(_stalled GREATER_EQUAL 2)
                file(REMOVE "${dest}")
                set(_stalled 0)
            endif()
        endif()
        if(_max_attempts GREATER 0 AND _attempt GREATER_EQUAL _max_attempts)
            duilib_error("deps.cef_download_failed" "deps.cef_download_failed_hint")
        endif()
        duilib_tf(_duilib_retry_line "deps.retry"
                  "what=download ${_name}" "attempt=${_attempt}" "delay=${_delay}")
        message(STATUS "${_duilib_retry_line}")
        _duilib_sleep("${_delay}")
        math(EXPR _attempt "${_attempt} + 1")
    endwhile()
endfunction()

# duilib_download_file_optional(<url> <dest> <out_ok>)
# 与 duilib_download_file 相同，但失败时返回 FALSE 而不是 FATAL_ERROR。
# 用于可选的辅助文件（如 CEF 官方发布的 <url>.sha1）：远端没有该文件或网络
# 短暂不可用时，调用方可以回退到其他校验方式或告警，不能因此阻断构建。
# 只重试有限次数，避免远端确实没有该文件（HTTP 404）时长时间等待。
function(duilib_download_file_optional url dest out_ok)
    get_filename_component(_dest_dir "${dest}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dest_dir}")

    _duilib_retry_settings(_max_attempts _delay)
    set(_max_tries 2)
    if(_max_attempts GREATER 0 AND _max_attempts LESS _max_tries)
        set(_max_tries "${_max_attempts}")
    endif()
    set(_connect_timeout "${DUILIB_DOWNLOAD_CONNECT_TIMEOUT}")
    if("${_connect_timeout}" STREQUAL "")
        set(_connect_timeout 30)
    endif()

    set(_attempt 1)
    while(TRUE)
        _duilib_download_once("${url}" "${dest}" "${_connect_timeout}" _rc)
        if(_rc EQUAL 0 AND EXISTS "${dest}")
            file(SIZE "${dest}" _size)
            if(_size GREATER 0)
                set(${out_ok} TRUE PARENT_SCOPE)
                return()
            endif()
        endif()
        # 删除本次残留（可能是空文件或续传用的半截文件），下次重新开始
        file(REMOVE "${dest}")
        if(_attempt GREATER_EQUAL _max_tries)
            set(${out_ok} FALSE PARENT_SCOPE)
            return()
        endif()
        duilib_tf(_duilib_retry_line "deps.retry_optional"
                  "url=${url}" "attempt=${_attempt}" "delay=${_delay}")
        message(STATUS "${_duilib_retry_line}")
        _duilib_sleep("${_delay}")
        math(EXPR _attempt "${_attempt} + 1")
    endwhile()
endfunction()

# 校验 sha256；expected 为空时仅告警并返回成功。
function(duilib_verify_sha256 path expected out_ok)
    if("${expected}" STREQUAL "")
        duilib_warn("deps.cef_no_sha")
        set(${out_ok} TRUE PARENT_SCOPE)
        return()
    endif()
    if(NOT EXISTS "${path}")
        set(${out_ok} FALSE PARENT_SCOPE)
        return()
    endif()
    file(SHA256 "${path}" _actual)
    string(TOLOWER "${_actual}" _actual_lower)
    string(TOLOWER "${expected}" _expected_lower)
    if(_actual_lower STREQUAL _expected_lower)
        set(${out_ok} TRUE PARENT_SCOPE)
    else()
        set(${out_ok} FALSE PARENT_SCOPE)
    endif()
endfunction()

# 校验 SHA1（CEF 官方为每个归档发布 <url>.sha1）；expected 为空时仅告警并返回成功。
function(duilib_verify_sha1 path expected out_ok)
    if("${expected}" STREQUAL "")
        duilib_warn("deps.cef_no_sha")
        set(${out_ok} TRUE PARENT_SCOPE)
        return()
    endif()
    if(NOT EXISTS "${path}")
        set(${out_ok} FALSE PARENT_SCOPE)
        return()
    endif()
    file(SHA1 "${path}" _actual)
    string(TOLOWER "${_actual}" _actual_lower)
    string(TOLOWER "${expected}" _expected_lower)
    if(_actual_lower STREQUAL _expected_lower)
        set(${out_ok} TRUE PARENT_SCOPE)
    else()
        set(${out_ok} FALSE PARENT_SCOPE)
    endif()
endfunction()
