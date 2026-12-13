/* =========================================================
   Dijkstra Maze Visualizer — JavaScript
   ========================================================= */

(function () {
    'use strict';

    const DIR_4 = [[-1,0],[0,1],[1,0],[0,-1]];
    const DIR_8 = [[-1,0],[-1,1],[0,1],[1,1],[1,0],[1,-1],[0,-1],[-1,-1]];

    let maze = null;
    let rows = 0, cols = 0;
    let startPos = null;
    let goalPos = null;
    let cellSize = 0;
    let diagonal = false;
    let searchResult = null;
    let animTimer = null;
    let animIndex = 0;

    const canvas = document.getElementById('maze-canvas');
    const ctx = canvas.getContext('2d');
    const emptyState = document.getElementById('empty-state');
    const fileInput = document.getElementById('file-input');
    const btnGenerate = document.getElementById('btn-generate');
    const btnLoad = document.getElementById('btn-load');
    const btnRun = document.getElementById('btn-run');
    const btnAnimate = document.getElementById('btn-animate');
    const btnReset = document.getElementById('btn-reset');
    const btnRandomSE = document.getElementById('btn-random-se');
    const sizeInput = document.getElementById('maze-size');
    const speedInput = document.getElementById('anim-speed');
    const speedLabel = document.getElementById('speed-label');
    const diagonalCheck = document.getElementById('diagonal-mode');
    const statReachable = document.getElementById('stat-reachable');
    const statCost = document.getElementById('stat-cost');
    const statMoves = document.getElementById('stat-moves');
    const statVisited = document.getElementById('stat-visited');
    const statTime = document.getElementById('stat-time');
    const statSize = document.getElementById('stat-size');

    function rand(min, max) {
        return Math.floor(Math.random() * (max - min + 1)) + min;
    }

    function shuffle(arr) {
        for (let i = arr.length - 1; i > 0; i--) {
            const j = rand(0, i);
            [arr[i], arr[j]] = [arr[j], arr[i]];
        }
        return arr;
    }

    function clamp(v, lo, hi) { return Math.max(lo, Math.min(hi, v)); }

    // ---- Maze Generation ----
    function generateMaze(n) {
        n = Math.max(5, n);
        if (n % 2 === 0) n++;
        const grid = Array.from({ length: n }, () => Array(n).fill(1));
        const stack = [];
        grid[1][1] = 0;
        stack.push([1, 1]);
        const dirs = [[0,1],[0,-1],[1,0],[-1,0]];
        while (stack.length > 0) {
            const [r, c] = stack[stack.length - 1];
            shuffle(dirs);
            let moved = false;
            for (const [dr, dc] of dirs) {
                const nr = r + 2 * dr, nc = c + 2 * dc;
                if (nr > 0 && nr < n - 1 && nc > 0 && nc < n - 1 && grid[nr][nc] === 1) {
                    grid[r + dr][c + dc] = 0;
                    grid[nr][nc] = 0;
                    stack.push([nr, nc]);
                    moved = true;
                    break;
                }
            }
            if (!moved) stack.pop();
        }
        const extraOpenings = Math.floor(n * n / 20);
        let opened = 0, tries = 0;
        while (opened < extraOpenings && tries < extraOpenings * 20) {
            tries++;
            const r = rand(1, n - 2), c = rand(1, n - 2);
            if (grid[r][c] === 1) { grid[r][c] = 0; opened++; }
        }
        startPos = { r: 1, c: 1 };
        goalPos = { r: n - 2, c: n - 2 };
        maze = grid.map(row => row.map(v => ({ wall: v === 1, weight: 1 })));
        addWeights(0.15, 5);
        rows = n; cols = n;
    }

    function addWeights(ratio, maxWeight) {
        maxWeight = Math.max(2, Math.min(9, maxWeight));
        for (const row of maze) {
            for (const cell of row) {
                if (!cell.wall && Math.random() < ratio) {
                    cell.weight = rand(2, maxWeight);
                }
            }
        }
    }

    // ---- Load File ----
    function loadFromText(text) {
        const lines = text.split('\n').map(l => l.trim()).filter(l => l.length > 0);
        let grid = [];
        let expectRows = -1, expectCols = -1;
        for (const line of lines) {
            const trimmed = line.trim();
            if (trimmed.length === 0) continue;
            const firstChar = trimmed[0];
            if (firstChar >= '0' && firstChar <= '9') {
                const parts = trimmed.split(/\s+/);
                if (parts.length >= 2) {
                    expectRows = parseInt(parts[0]);
                    expectCols = parseInt(parts[1]);
                }
                continue;
            }
            const stripped = trimmed.replace(/\s/g, '');
            if (stripped.length > 0) grid.push(stripped);
        }
        rows = grid.length;
        cols = rows > 0 ? grid[0].length : 0;
        if (expectRows >= 0 && (rows !== expectRows || cols !== expectCols)) {
            alert('Kích thước không khớp!');
            return false;
        }
        if (rows === 0) { alert('File rỗng!'); return false; }

        maze = grid.map(row =>
            row.split('').map(ch => {
                if (ch === '1') return { wall: true, weight: 0 };
                if (ch >= '2' && ch <= '9') return { wall: false, weight: parseInt(ch) };
                return { wall: false, weight: 1 };
            })
        );
        startPos = null; goalPos = null;
        for (let r = 0; r < rows; r++) {
            for (let c = 0; c < cols; c++) {
                const ch = grid[r][c];
                if (ch === 'S') startPos = { r, c };
                if (ch === 'E') goalPos = { r, c };
            }
        }
        if (!startPos) {
            for (let r = 0; r < rows && !startPos; r++)
                for (let c = 0; c < cols && !startPos; c++)
                    if (!maze[r][c].wall) startPos = { r, c };
        }
        if (!goalPos) {
            for (let r = rows - 1; r >= 0 && !goalPos; r--)
                for (let c = cols - 1; c >= 0 && !goalPos; c--)
                    if (!maze[r][c].wall && (r !== startPos.r || c !== startPos.c)) goalPos = { r, c };
        }
        sizeInput.value = Math.max(rows, cols);
        return true;
    }

    // ---- Dijkstra ----
    function dijkstra(sr, sc, er, ec) {
        const dirs = diagonal ? DIR_8 : DIR_4;
        const visited = Array.from({ length: rows }, () => Array(cols).fill(false));
        const dist = Array.from({ length: rows }, () => Array(cols).fill(Infinity));
        const parent = Array.from({ length: rows }, () => Array(cols).fill(null));
        const visitOrder = [];
        const nid = (r, c) => r * cols + c;

        const h = [];
        dist[sr][sc] = 0;
        h.push([0, sr, sc]);

        while (h.length > 0) {
            h.sort((a, b) => a[0] - b[0]);
            const [d, r, c] = h.shift();
            if (visited[r][c]) continue;
            visited[r][c] = true;
            visitOrder.push(nid(r, c));
            if (r === er && c === ec) break;

            for (const [dr, dc] of dirs) {
                const nr = r + dr, nc = c + dc;
                if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
                if (maze[nr][nc].wall) continue;
                if (diagonal && dr !== 0 && dc !== 0) {
                    if (maze[r + dr][c].wall || maze[r][c + dc].wall) continue;
                }
                const moveCost = (dr !== 0 && dc !== 0) ? maze[nr][nc].weight * 1.414 : maze[nr][nc].weight;
                const newDist = d + moveCost;
                if (newDist < dist[nr][nc]) {
                    dist[nr][nc] = newDist;
                    parent[nr][nc] = [r, c];
                    h.push([newDist, nr, nc]);
                }
            }
        }

        const reachable = dist[er][ec] < Infinity;
        let path = [];
        let totalCost = 0;
        if (reachable) {
            totalCost = dist[er][ec];
            let cur = [er, ec];
            while (cur) {
                path.unshift(nid(cur[0], cur[1]));
                cur = parent[cur[0]][cur[1]];
            }
        }
        return { reachable, totalCost, path, visitOrder, nodesExpanded: visitOrder.length };
    }

    // ---- Rendering ----
    function calcCellSize() {
        if (!maze) return 20;
        const container = canvas.parentElement;
        const maxW = container.clientWidth - 40;
        const maxH = window.innerHeight * 0.6;
        return Math.max(6, Math.floor(Math.min(maxW / cols, maxH / rows, 36)));
    }

    function resizeCanvas() {
        if (!maze) return;
        cellSize = calcCellSize();
        canvas.width = cellSize * cols;
        canvas.height = cellSize * rows;
        canvas.style.display = 'block';
        emptyState.style.display = 'none';
    }

    function drawMaze() {
        if (!maze) return;
        const cs = cellSize;
        ctx.clearRect(0, 0, canvas.width, canvas.height);

        const isAnimating = animTimer !== null;
        const showPath = !isAnimating && searchResult && searchResult.reachable;

        // Build visited set
        const visitedSet = new Set();
        if (searchResult) {
            const limit = isAnimating ? animIndex + 1 : searchResult.visitOrder.length;
            for (let i = 0; i < Math.min(limit, searchResult.visitOrder.length); i++) {
                const id = searchResult.visitOrder[i];
                visitedSet.add(`${Math.floor(id / cols)},${id % cols}`);
            }
        }

        // Build path set (only when animation is done)
        const pathSet = new Set();
        if (showPath) {
            for (const id of searchResult.path) {
                pathSet.add(`${Math.floor(id / cols)},${id % cols}`);
            }
        }

        for (let r = 0; r < rows; r++) {
            for (let c = 0; c < cols; c++) {
                const cell = maze[r][c];
                const x = c * cs, y = r * cs;
                const key = `${r},${c}`;
                const isStart = startPos && r === startPos.r && c === startPos.c;
                const isGoal = goalPos && r === goalPos.r && c === goalPos.c;
                const isPath = pathSet.has(key) && !isStart && !isGoal;
                const isVisited = visitedSet.has(key) && !isPath && !isStart && !isGoal;

                // Priority: Wall > Path > Visited > Floor
                if (cell.wall) {
                    ctx.fillStyle = '#1a1a2e';
                    ctx.fillRect(x, y, cs, cs);
                } else if (isPath) {
                    ctx.fillStyle = '#00e676';
                    ctx.fillRect(x, y, cs, cs);
                } else if (isVisited) {
                    ctx.fillStyle = '#ffb74d';
                    ctx.fillRect(x, y, cs, cs);
                } else if (cell.weight > 1) {
                    const t = (cell.weight - 1) / 8;
                    ctx.fillStyle = `rgb(${Math.round(180 + t * 30)}, ${Math.round(190 + t * 20)}, 255)`;
                    ctx.fillRect(x, y, cs, cs);
                } else {
                    ctx.fillStyle = '#f0f4f8';
                    ctx.fillRect(x, y, cs, cs);
                }

                // Weight text
                if (!cell.wall && cell.weight > 1 && cs >= 14 && !isStart && !isGoal && !isPath && !isVisited) {
                    ctx.fillStyle = cell.weight >= 5 ? 'rgba(255,255,255,0.9)' : 'rgba(30, 20, 80, 0.7)';
                    ctx.font = `bold ${Math.max(8, cs * 0.44)}px 'Courier New', monospace`;
                    ctx.textAlign = 'center';
                    ctx.textBaseline = 'middle';
                    ctx.fillText(cell.weight.toString(), x + cs / 2, y + cs / 2);
                }

                // Start
                if (isStart) {
                    const cx = x + cs / 2, cy = y + cs / 2;
                    ctx.fillStyle = '#ff1744';
                    ctx.beginPath();
                    ctx.arc(cx, cy, cs * 0.36, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.fillStyle = '#fff';
                    ctx.font = `bold ${Math.max(8, cs * 0.48)}px 'Segoe UI', sans-serif`;
                    ctx.textAlign = 'center';
                    ctx.textBaseline = 'middle';
                    ctx.fillText('S', cx, cy + 1);
                }

                // Goal
                if (isGoal) {
                    const cx = x + cs / 2, cy = y + cs / 2;
                    ctx.fillStyle = '#448aff';
                    ctx.beginPath();
                    ctx.arc(cx, cy, cs * 0.36, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.fillStyle = '#fff';
                    ctx.font = `bold ${Math.max(8, cs * 0.48)}px 'Segoe UI', sans-serif`;
                    ctx.textAlign = 'center';
                    ctx.textBaseline = 'middle';
                    ctx.fillText('E', cx, cy + 1);
                }

                // Grid lines
                if (cs >= 8) {
                    ctx.fillStyle = 'rgba(0, 0, 0, 0.4)';
                    ctx.fillRect(x, y + cs - 1, cs, 1);
                    ctx.fillRect(x + cs - 1, y, 1, cs);
                }
            }
        }
    }

    // ---- Stats ----
    function updateStats() {
        statSize.textContent = `${rows} x ${cols}`;
        if (!searchResult) {
            statReachable.textContent = '--'; statReachable.className = 'stat-value';
            statCost.textContent = '--'; statMoves.textContent = '--';
            statVisited.textContent = '--'; statTime.textContent = '--';
            return;
        }
        const animating = animTimer !== null;
        const shown = animating ? animIndex + 1 : searchResult.visitOrder.length;
        const animDone = !animating && searchResult.visitOrder.length > 0;

        if (searchResult.reachable) {
            statReachable.textContent = animDone ? 'YES' : (animating ? 'RUNNING...' : 'YES');
            statReachable.className = 'stat-value' + (animDone ? ' yes' : '');
            statCost.textContent = animDone ? searchResult.totalCost.toFixed(1) : '...';
            statMoves.textContent = animDone ? (searchResult.path.length - 1) : '...';
        } else {
            statReachable.textContent = 'NO';
            statReachable.className = 'stat-value no';
            statCost.textContent = '--'; statMoves.textContent = '--';
        }
        statVisited.textContent = `${shown} / ${searchResult.visitOrder.length}`;
        statTime.textContent = searchResult.searchMs ? searchResult.searchMs.toFixed(2) + ' ms' : '--';
    }

    // ---- Animation ----
    function startAnimation() {
        stopAnimation();
        if (!searchResult || searchResult.visitOrder.length === 0) {
            runSearch(true);
            if (!searchResult || searchResult.visitOrder.length === 0) return;
        }
        animIndex = 0;
        resizeCanvas();
        drawMaze();
        animTimer = setInterval(() => {
            const speed = parseInt(speedInput.value);
            const reveal = Math.max(1, Math.floor(speed / 6));
            animIndex = Math.min(animIndex + reveal, searchResult.visitOrder.length - 1);
            drawMaze();
            updateStats();
            if (animIndex >= searchResult.visitOrder.length - 1) {
                stopAnimation();
                drawMaze();
                updateStats();
            }
        }, 50);
    }

    function stopAnimation() {
        if (animTimer) { clearInterval(animTimer); animTimer = null; }
        animIndex = 0;
    }

    // ---- Actions ----
    function runSearch(silent) {
        stopAnimation();
        if (!maze || !startPos || !goalPos) return;
        const t0 = performance.now();
        searchResult = dijkstra(startPos.r, startPos.c, goalPos.r, goalPos.c);
        searchResult.searchMs = performance.now() - t0;
        if (!silent) {
            resizeCanvas(); drawMaze(); updateStats();
        }
    }

    function resetSearch() {
        stopAnimation();
        searchResult = null;
        resizeCanvas(); drawMaze(); updateStats();
    }

    function randomizeStartEnd() {
        if (!maze) return;
        const walkable = [];
        for (let r = 0; r < rows; r++)
            for (let c = 0; c < cols; c++)
                if (!maze[r][c].wall) walkable.push({ r, c });
        if (walkable.length < 2) return;
        shuffle(walkable);
        startPos = walkable[0];
        goalPos = walkable[1];
        resetSearch();
    }

    // ---- Events ----
    btnGenerate.addEventListener('click', () => {
        stopAnimation(); searchResult = null;
        const size = parseInt(sizeInput.value) || 21;
        generateMaze(size);
        resizeCanvas(); drawMaze(); updateStats();
    });

    btnLoad.addEventListener('click', () => fileInput.click());
    fileInput.addEventListener('change', (e) => {
        const file = e.target.files[0];
        if (!file) return;
        const reader = new FileReader();
        reader.onload = (ev) => {
            stopAnimation(); searchResult = null;
            if (loadFromText(ev.target.result)) { resizeCanvas(); drawMaze(); updateStats(); }
        };
        reader.readAsText(file);
        fileInput.value = '';
    });

    btnRun.addEventListener('click', () => runSearch(false));
    btnAnimate.addEventListener('click', startAnimation);
    btnReset.addEventListener('click', resetSearch);
    btnRandomSE.addEventListener('click', randomizeStartEnd);

    speedInput.addEventListener('input', () => { speedLabel.textContent = speedInput.value; });

    diagonalCheck.addEventListener('change', () => {
        const toggle = document.getElementById('diagonal-toggle');
        if (diagonalCheck.checked) toggle.classList.add('active');
        else toggle.classList.remove('active');
        diagonal = diagonalCheck.checked;
        resetSearch();
    });

    const diagToggle = document.getElementById('diagonal-toggle');
    diagToggle.addEventListener('click', () => {
        diagonalCheck.checked = !diagonalCheck.checked;
        diagonalCheck.dispatchEvent(new Event('change'));
    });

    canvas.addEventListener('click', (e) => {
        if (!maze) return;
        const rect = canvas.getBoundingClientRect();
        const c = Math.floor((e.clientX - rect.left) / cellSize);
        const r = Math.floor((e.clientY - rect.top) / cellSize);
        if (r < 0 || r >= rows || c < 0 || c >= cols) return;
        if (maze[r][c].wall) return;
        if (e.shiftKey) { goalPos = { r, c }; }
        else if (e.ctrlKey || e.metaKey) { startPos = { r, c }; }
        else {
            const ds = startPos ? Math.abs(r - startPos.r) + Math.abs(c - startPos.c) : 999;
            const dg = goalPos ? Math.abs(r - goalPos.r) + Math.abs(c - goalPos.c) : 999;
            if (ds <= dg) startPos = { r, c }; else goalPos = { r, c };
        }
        resetSearch(); drawMaze();
    });

    document.addEventListener('keydown', (e) => {
        if (e.target.tagName === 'INPUT') return;
        switch (e.key) {
            case 'g': btnGenerate.click(); break;
            case 'l': btnLoad.click(); break;
            case 'r': btnRun.click(); break;
            case 'a': btnAnimate.click(); break;
            case 'x': btnReset.click(); break;
            case 'd': btnRandomSE.click(); break;
        }
    });

    let resizeTimeout;
    window.addEventListener('resize', () => {
        clearTimeout(resizeTimeout);
        resizeTimeout = setTimeout(() => { if (maze) { resizeCanvas(); drawMaze(); } }, 200);
    });

    window.addEventListener('DOMContentLoaded', () => {
        generateMaze(parseInt(sizeInput.value) || 21);
        resizeCanvas(); drawMaze(); updateStats();
    });

    window.__viz = {
        generateMaze, loadFromText, runSearch, resetSearch,
        startAnimation, stopAnimation, randomizeStartEnd,
        get mazeData() { return maze; }, get rows() { return rows; }, get cols() { return cols; },
        get startPos() { return startPos; }, get goalPos() { return goalPos; },
        get result() { return searchResult; },
    };

})();
