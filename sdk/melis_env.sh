MELIS_BASE=$(pwd)

function callstack()
{
    python ${MELIS_BASE}/tools/python/backtrace_parser.py $1 ${MELIS_BASE}/epos/__image.axf
}
function croot()
{
    cd ${MELIS_BASE}
}
function cepos()
{
    cd ${MELIS_BASE}/epos
}
function cshell()
{
    cd ${MELIS_BASE}/livedesk/beetles/shell
}
function capp()
{
    cd ${MELIS_BASE}/livedesk/beetles/applets
}
function check_addr()
{
    addr2line -fe __image.axf $1
}
function check_memory()
{
    python ${MELIS_BASE}/tools/python/memory_parser.py $1 ${MELIS_BASE}/epos/__image.axf
}
if [ -e ${MELIS_BASE}/lunch.sh ] ; then
	source ${MELIS_BASE}/lunch.sh
fi