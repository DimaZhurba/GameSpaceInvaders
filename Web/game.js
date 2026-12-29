// Отримуємо canvas з HTML
const canvas = document.getElementById("game");

// Отримуємо інструмент для малювання
const ctx = canvas.getContext("2d");

let bullets = [];
let enemies = [];
let players = [];
let sizes = null;
let hud = null;
let gameOver = false;
let gameFont = "sans-serif";
const textures = {};

// Connect to the same host serving this page; HTTPS pages use secure WebSockets.
const socketProtocol = window.location.protocol === "https:" ? "wss:" : "ws:";
const socket = new WebSocket(`${socketProtocol}//${window.location.host}`);

socket.onopen = () => {
    console.log("Успішно підключено до сервера гри!");
    for (const direction of heldDirections) {
        sendMovement(direction, true);
    }
    if (browserMouseHeld) sendShoot(true);
};

socket.onmessage = (event) => {
    // 2. Отримуємо оновлені дані від C++ хоста
    try {
        const state = JSON.parse(event.data);

        if (state.canvas) {
            canvas.width = state.canvas.width;
            canvas.height = state.canvas.height;
        }
        if (state.sizes) sizes = state.sizes;
        if (state.textures) {
            for (const [name, source] of Object.entries(state.textures)) {
                const image = new Image();
                image.src = source;
                textures[name] = image;
            }
        }
        if (state.font) {
            new FontFace("game-font", `url(${state.font})`).load()
                .then(font => {
                    document.fonts.add(font);
                    gameFont = "game-font";
                })
                .catch(error => console.error("Failed to load game font:", error));
        }
        if (typeof state.gameOver === "boolean") gameOver = state.gameOver;
        if (!gameOver && state.hud) hud = state.hud;
        if (Array.isArray(state.bullets)) bullets = state.bullets;
        if (Array.isArray(state.enemies)) enemies = state.enemies;
        if (Array.isArray(state.players)) players = state.players;
    } catch (e) {
        console.error("Помилка розбору JSON від сервера:", e);
    }
};

socket.onclose = () => {
    console.log("З'єднання з сервером втрачено.");
};

socket.onerror = (error) => {
    console.error("Помилка WebSocket:", error);
};

// Функція малювання
function draw() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);

    if (textures.background?.complete && textures.background.naturalWidth) {
        ctx.drawImage(textures.background, 0, 0, canvas.width, canvas.height);
    }
    if (!sizes) return;

    for (const enemy of enemies) {
        if (textures.enemy?.complete && textures.enemy.naturalWidth) {
            ctx.save();
            ctx.translate(enemy.x + sizes.enemy.width / 2, enemy.y + sizes.enemy.height / 2);
            ctx.rotate(Math.PI);
            ctx.drawImage(textures.enemy, -sizes.enemy.width / 2, -sizes.enemy.height / 2,
                sizes.enemy.width, sizes.enemy.height);
            ctx.restore();
        } else {
            ctx.fillStyle = "red";
            ctx.fillRect(enemy.x, enemy.y, sizes.enemy.width, sizes.enemy.height);
        }
    }

    for (const bullet of bullets) {
        if (textures.bullet?.complete && textures.bullet.naturalWidth) {
            ctx.drawImage(textures.bullet, bullet.x, bullet.y, sizes.bullet.width, sizes.bullet.height);
        } else {
            ctx.fillStyle = "yellow";
            ctx.fillRect(bullet.x, bullet.y, sizes.bullet.width, sizes.bullet.height);
        }
    }

    for (const player of players) {
        if (textures.player?.complete && textures.player.naturalWidth) {
            ctx.drawImage(textures.player, player.x, player.y, sizes.player.width, sizes.player.height);
        } else {
            ctx.fillStyle = "green";
            ctx.fillRect(player.x, player.y, sizes.player.width, sizes.player.height);
        }
    }

    if (hud) {
        ctx.font = `24px ${gameFont}`;
        ctx.fillStyle = "white";
        ctx.textAlign = "left";
        ctx.textBaseline = "top";
        ctx.fillText(`Points: ${hud.points}`, 0, 0);
        ctx.fillText(`Health: ${hud.health}/${hud.maxHealth}`, 0, 29);

        const background = hud.healthBarBackground;
        ctx.fillStyle = "rgb(25, 25, 25)";
        ctx.fillRect(background.x, background.y, background.width, background.height);
        ctx.strokeStyle = "rgb(125, 125, 125)";
        ctx.lineWidth = 3;
        ctx.strokeRect(background.x, background.y, background.width, background.height);

        const bar = hud.healthBar;
        ctx.fillStyle = "red";
        ctx.fillRect(bar.x, bar.y, bar.width, bar.height);
    }

    if (gameOver) {
        ctx.save();
        ctx.font = `48px ${gameFont}`;
        ctx.fillStyle = "red";
        ctx.textAlign = "center";
        ctx.textBaseline = "middle";
        ctx.fillText("Game Over", canvas.width / 2, canvas.height / 2);
        ctx.restore();
    }
}

// Головний цикл малювання
function gameLoop() {
    draw();
    requestAnimationFrame(gameLoop);
}

gameLoop();

const movementKeys = {
    KeyA: "left",
    KeyD: "right",
    KeyW: "up",
    KeyS: "down"
};
const heldDirections = new Set();
let browserMouseHeld = false;

function sendMovement(direction, pressed) {
    if (socket.readyState === WebSocket.OPEN) {
        socket.send(JSON.stringify({ type: "move", direction, pressed }));
    }
}

function sendAction(type) {
    if (socket.readyState === WebSocket.OPEN) {
        socket.send(JSON.stringify({ type }));
    }
}

function sendShoot(pressed) {
    if (socket.readyState === WebSocket.OPEN) {
        socket.send(JSON.stringify({ type: "shoot", pressed }));
    }
}

canvas.addEventListener("mousedown", function(event) {
    if (event.button !== 0) return;

    event.preventDefault();
    if (browserMouseHeld) return;

    browserMouseHeld = true;
    sendShoot(true);
});

window.addEventListener("mouseup", function(event) {
    if (event.button !== 0 || !browserMouseHeld) return;

    browserMouseHeld = false;
    sendShoot(false);
});

document.addEventListener("keydown", function(event) {
    if (event.code === "Escape") {
        event.preventDefault();
        if (!event.repeat) sendAction("quit");
        return;
    }

    const direction = movementKeys[event.code];
    if (!direction) return;

    event.preventDefault();
    if (event.repeat || heldDirections.has(direction)) return;

    heldDirections.add(direction);
    sendMovement(direction, true);
});

document.addEventListener("keyup", function(event) {
    const direction = movementKeys[event.code];
    if (!direction) return;

    event.preventDefault();
    heldDirections.delete(direction);
    sendMovement(direction, false);
});

window.addEventListener("blur", function() {
    for (const direction of heldDirections) {
        sendMovement(direction, false);
    }
    heldDirections.clear();

    if (browserMouseHeld) {
        browserMouseHeld = false;
        sendShoot(false);
    }
});
