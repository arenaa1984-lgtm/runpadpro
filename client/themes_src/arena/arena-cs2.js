// ARENA theme source: native Runpad action, IE7 compatible.
// The existing CS2 PRIME tile calls ArenaPrime(). No external click script.
var arenaPrimeLastClick = 0;
function ArenaPrimeError(message) {
    if (ArenaOpen('CS2 PRIME')) Txt(A('modalText'), message);
    return false;
}
function ArenaPrime() {
    if (arenaShaded || !arenaHost) return false;
    var now = new Date().getTime();
    if (now - arenaPrimeLastClick < 6000) return false;
    arenaPrimeLastClick = now;
    try {
        ArenaClose();
        window.external.doShellExec('arena-internal:cs2-prime', '');
    } catch (e) {
        arenaPrimeLastClick = 0;
        return ArenaPrimeError('Native Runpad CS2 PRIME command failed.');
    }
    return false;
}
