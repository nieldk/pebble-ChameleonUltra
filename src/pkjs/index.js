var BRIDGE = 'http://127.0.0.1:8765';
var CMD_SCAN = 1;
var CMD_NEXT = 2;
var CMD_PREV = 3;
var CMD_NEXT_JUMP = 4;
var CMD_PREV_JUMP = 5;
var JUMP = 5;   // pages per long-press

var card = null;   // last scan
var cache = {};    // page -> text
var page = -1;     // -1: card info
var busy = false;

function token() {
    var t = localStorage.getItem('token');
    if (!t) {
        t = '';
        while (t.length < 32) {
            t += Math.floor(Math.random() * 16).toString(16);
        }
        localStorage.setItem('token', t);
    }
    return t;
}

function show(text, small, logo) {
    Pebble.sendAppMessage({ TEXT: text.substring(0, 199), SMALL: small ? 1 : 0, LOGO: logo ? 1 : 0 });
}

// status screen, no card data
function status(text) {
    show(text, false, true);
}

function vibrate() {
    Pebble.sendAppMessage({ VIBE: 1 });
}

function fail(text) {
    busy = false;
    status(text);
}

function get(path, done) {
    var x = new XMLHttpRequest();
    x.onload = function () {
        var r;
        try {
            r = JSON.parse(x.responseText);
        } catch (e) {
            fail('Bad reply');
            return;
        }
        busy = false;
        done(r);
    };
    x.onerror = x.ontimeout = function () {
        fail('No bridge');
    };
    busy = true;
    x.open('GET', BRIDGE + path);
    x.timeout = 25000;
    x.send();
}

function info() {
    page = -1;
    show(card.type + '\n' + card.uid + '\nATQA ' + card.atqa + '\nSAK ' + card.sak);
}

function scan() {
    card = null;
    cache = {};
    show('Reading...');
    get('/scan?t=' + token(), function (r) {
        if (!r.ok) {
            status(r.err);
            return;
        }
        card = r;
        info();
    });
}

function format(r) {
    var text = 'Sector ' + r.sector + '  blk ' + r.block;
    r.data.forEach(function (d) {
        text += '\n' + d.substring(0, 16) + '\n' + d.substring(16);
    });
    return text;
}

// moves by delta pages, clamped to the card; a buzz if already at that edge
function move(delta) {
    var target = page + delta;
    if (target > card.pages - 1) {
        target = card.pages - 1;
    }
    if (target < -1) {
        target = -1;
    }
    if (target === page) {
        vibrate();
        return;
    }
    open(target);
}

function open(p) {
    if (p < 0) {
        info();
        return;
    }
    if (cache[p]) {
        page = p;
        show(cache[p], true);
        return;
    }
    show('Reading...\n' + (p + 1) + '/' + card.pages);
    get('/read?p=' + p + '&t=' + token(), function (r) {
        page = p;
        if (r.ok && r.uid !== card.uid) {
            card = null;
            status('Card changed\nSELECT: read');
        } else if (!r.ok) {
            show('Page ' + (p + 1) + '\n' + r.err);
        } else {
            cache[p] = format(r);
            show(cache[p], true);
        }
    });
}

Pebble.addEventListener('ready', function () {
    get('/ping', function () {
        status('Bridge OK\nSELECT: read');
    });
});

Pebble.addEventListener('appmessage', function (e) {
    var cmd = e.payload.CMD;
    if (busy) {
        return;
    }
    if (cmd === CMD_SCAN) {
        scan();
    } else if (card && card.pages) {
        if (cmd === CMD_NEXT) {
            move(1);
        } else if (cmd === CMD_PREV) {
            move(-1);
        } else if (cmd === CMD_NEXT_JUMP) {
            move(JUMP);
        } else if (cmd === CMD_PREV_JUMP) {
            move(-JUMP);
        }
    }
});
