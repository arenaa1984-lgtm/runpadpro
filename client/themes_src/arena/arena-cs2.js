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
        window.external.doShellExec('arena-internal:cs2-prime');
    } catch (e) {
        arenaPrimeLastClick = 0;
        return ArenaPrimeError('Native Runpad CS2 PRIME command failed.');
    }
    return false;
}

// Native launch routes for the other three tiles. IE7-compatible.
function ArenaGame(game) {
    if (arenaShaded || !arenaHost) return false;
    var actions = ['','arena-internal:pubg','arena-internal:gta-online','arena-internal:rust'];
    if (game < 1 || game > 3) return false;
    var now = new Date().getTime();
    if (now - arenaPrimeLastClick < 6000) return false;
    arenaPrimeLastClick = now;
    try { ArenaClose(); window.external.doShellExec(actions[game]); }
    catch (e) { arenaPrimeLastClick = 0; return ArenaPrimeError('Native game launch failed.'); }
    return false;
}
