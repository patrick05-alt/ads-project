const fs = require('fs');

const server_js = `const express = require('express');
const cors = require('cors');
const { spawn } = require('child_process');
const http = require('http');
const WebSocket = require('ws');
const path = require('path');
const fs = require('fs');

const app = express();
app.use(cors());
app.use(express.json());

const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

const enginePath = path.join(__dirname, '..', 'core-engine', 'engine.exe');
let engineProcess = null;

// Read dataset
const dataPath = path.join(__dirname, '..', 'data.json');
let dataset = [];
let numericKeys = [];
let textKeys = [];

if (fs.existsSync(dataPath)) {
    dataset = JSON.parse(fs.readFileSync(dataPath, 'utf-8'));
    if (dataset.length > 0) {
        const sample = dataset[0];
        numericKeys = Object.keys(sample).filter(k => typeof sample[k] === 'number' && k !== 'id');
        textKeys = Object.keys(sample).filter(k => typeof sample[k] === 'string');
    }
}

const saveDataset = () => {
    fs.writeFileSync(dataPath, JSON.stringify(dataset, null, 2));
};

try {
    engineProcess = spawn(enginePath, [], { cwd: path.join(__dirname, '..', 'core-engine') });
    console.log('Started C++ Core Engine');

    engineProcess.stdout.on('data', (data) => {
        const output = data.toString().trim();
        const lines = output.split('\\n');
        
        lines.forEach(line => {
            if (line) {
                try {
                    const parsed = JSON.parse(line);
                    wss.clients.forEach(client => {
                        if (client.readyState === WebSocket.OPEN) {
                            client.send(JSON.stringify(parsed));
                        }
                    });
                } catch (e) {
                    // console.error('Failed to parse engine output:', line);
                }
            }
        });
    });

    engineProcess.stderr.on('data', (data) => {
        console.error(\`Engine Error: \${data}\`);
    });

    // Initialize C++ engine dynamically!
    // 1. Create indexes for all numeric keys
    numericKeys.forEach(key => {
        engineProcess.stdin.write(\`create_index \${key}\\n\`);
    });

    // 2. Insert all records
    dataset.forEach(rec => {
        let cmd = \`insert \${rec.id} \${numericKeys.length}\`;
        numericKeys.forEach(k => { cmd += \` \${k} \${rec[k]}\`; });
        engineProcess.stdin.write(cmd + '\\n');
    });

} catch (err) {
    console.error('Failed to start C++ engine. Did you compile it?', err);
}

app.get('/api/schema', (req, res) => {
    res.json({ numericKeys, textKeys });
});

app.get('/api/users', (req, res) => {
    res.json({ action: 'all_users', users: dataset });
});

app.post('/api/insert', (req, res) => {
    const rec = req.body;
    if (rec.id !== undefined && engineProcess) {
        // Remove old if exists
        dataset = dataset.filter(u => u.id !== rec.id);
        
        // Ensure numeric keys are properly casted
        numericKeys.forEach(k => {
            if (rec[k] !== undefined) rec[k] = Number(rec[k]);
        });
        
        dataset.push(rec);
        saveDataset();

        let cmd = \`insert \${rec.id} \${numericKeys.length}\`;
        numericKeys.forEach(k => { cmd += \` \${k} \${rec[k] || 0}\`; });
        engineProcess.stdin.write(cmd + '\\n');
        
        res.json({ success: true, message: \`Inserted Record \${rec.id}\` });
    } else {
        res.status(400).json({ error: 'Invalid input' });
    }
});

app.post('/api/delete', (req, res) => {
    const { id } = req.body;
    if (id !== undefined && engineProcess) {
        dataset = dataset.filter(u => u.id !== id);
        saveDataset();
        engineProcess.stdin.write(\`delete \${id}\\n\`);
        res.json({ success: true, message: \`Deleted Record \${id}\` });
    } else {
        res.status(400).json({ error: 'Invalid input' });
    }
});

app.post('/api/load_tree', (req, res) => {
    const { tree } = req.body;
    if (tree && engineProcess) {
        engineProcess.stdin.write(\`set_active_tree \${tree}\\n\`);
        engineProcess.stdin.write(\`dump_tree \${tree}\\n\`);
        res.json({ success: true });
    }
});

app.post('/api/search', (req, res) => {
    const { key } = req.body;
    if (key !== undefined && engineProcess) {
        engineProcess.stdin.write(\`search \${key}\\n\`);
        res.json({ success: true });
    }
});

app.post('/api/range_query', (req, res) => {
    const { min, max } = req.body;
    if (min !== undefined && max !== undefined && engineProcess) {
        engineProcess.stdin.write(\`range_query \${min} \${max}\\n\`);
        res.json({ success: true });
    }
});

server.listen(3001, () => {
    console.log('Dynamic API running on port 3001');
});
\`

fs.writeFileSync('c:/Users/Lebowski/Documents/School/ads/project/api-layer/server.js', server_js);
console.log('Updated server.js');`
