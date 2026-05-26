import React, { useState, useEffect, useCallback, useRef } from 'react';
import ReactFlow, { 
  Background, Controls, applyNodeChanges, applyEdgeChanges,
  Handle, Position, useReactFlow, ReactFlowProvider
} from 'reactflow';
import 'reactflow/dist/style.css';
import dagre from 'dagre';

const CustomNode = ({ data }) => {
  if (data.isBTree) {
    return (
      <div className={`react-flow__node-custom btree ${data.highlight ? 'traverse' : ''}`}>
        <Handle type="target" position={Position.Top} style={{ visibility: 'hidden' }} />
        {data.keys.map((k, i) => (
          <div key={i} className="btree-key"
               onMouseEnter={(e) => data.onHover(k.id, e)}
               onMouseLeave={() => data.onHover(null)}>
            <span style={{color:'#94a3b8',fontSize:'9px'}}>ID:{k.id}</span>
            <span style={{fontWeight:'bold',color:'#fff'}}>{k.key}</span>
          </div>
        ))}
        <Handle type="source" position={Position.Bottom} style={{ visibility: 'hidden' }} />
      </div>
    );
  }
  return (
    <div className={`react-flow__node-custom ${data.color||'standard'} ${data.highlight?'traverse':''}`}
         onMouseEnter={(e) => data.onHover(data.id, e)}
         onMouseLeave={() => data.onHover(null)}>
      <Handle type="target" position={Position.Top} style={{ visibility: 'hidden' }} />
      <span style={{fontSize:'10px',opacity:0.8}}>{data.criteriaLabel}: {data.key}</span>
      <span style={{fontSize:'14px'}}>ID: {data.id}</span>
      <Handle type="source" position={Position.Bottom} style={{ visibility: 'hidden' }} />
    </div>
  );
};

const nodeTypes = { custom: CustomNode };

const getLayoutedElements = (nodes, edges) => {
  const g = new dagre.graphlib.Graph();
  g.setDefaultEdgeLabel(() => ({}));
  g.setGraph({ rankdir: 'TB', nodesep: 60, ranksep: 80 });
  nodes.forEach(n => {
    const w = n.data.isBTree ? Math.max(80, n.data.keys.length * 50) : 80;
    g.setNode(n.id, { width: w, height: 60 });
  });
  edges.forEach(e => g.setEdge(e.source, e.target));
  dagre.layout(g);
  nodes.forEach(n => {
    const pos = g.node(n.id);
    n.position = { x: pos.x - g.node(n.id).width / 2, y: pos.y - 30 };
  });
  return { nodes, edges };
};

const STRUCT_COLORS = {
  'rb-tree': '#818cf8',
  'b-tree': '#38bdf8',
  'bst': '#34d399',
  'binomial': '#f59e0b',
};

function FlowCanvas({ nodes, edges, onNodesChange, onEdgesChange, highlightedId }) {
  const { fitView, setCenter } = useReactFlow();

  useEffect(() => {
    if (highlightedId) {
      const node = nodes.find(n => n.id === String(highlightedId));
      if (node) {
        setCenter(node.position.x + 40, node.position.y + 30, { zoom: 1.5, duration: 400 });
      }
    } else {
      fitView({ duration: 800, padding: 0.1 });
    }
  }, [highlightedId, nodes, setCenter, fitView]); 

  useEffect(() => { fitView({ duration: 400 }); }, [nodes.length]);

  return (
    <ReactFlow nodes={nodes} edges={edges}
      onNodesChange={onNodesChange} onEdgesChange={onEdgesChange}
      nodeTypes={nodeTypes} fitView proOptions={{ hideAttribution: true }}>
      <Background color="#334155" gap={20} size={2} />
      <Controls />
    </ReactFlow>
  );
}

export default function App() {
  const [nodes, setNodes] = useState([]);
  const [edges, setEdges] = useState([]);
  const [logs, setLogs] = useState([]);
  const [usersDict, setUsersDict] = useState({});
  const [schema, setSchema] = useState({ numericKeys: [], textKeys: [] });

  // Hover
  const [hoveredId, setHoveredId] = useState(null);
  const [tooltipPos, setTooltipPos] = useState({x:0,y:0});
  const hoverTimeout = useRef(null);
  const [highlightedId, setHighlightedId] = useState(null);

  // Edit / Insert
  const [editingUser, setEditingUser] = useState(null);
  const [formState, setFormState] = useState({ id: '' });
  const [deleteId, setDeleteId] = useState('');
  const [searchKey, setSearchKey] = useState('');
  const [rangeMin, setRangeMin] = useState('');
  const [rangeMax, setRangeMax] = useState('');

  // Analytics
  const [stats, setStats] = useState({ inserts: 0, deletes: 0, searches: 0, lastOps: 0, totalOps: 0 });

  // View
  const [structure, setStructure] = useState('rb-tree');
  const [criteria, setCriteria] = useState('id');

  const ws = useRef(null);
  const recordedFrames = useRef([]);
  const [frameIdx, setFrameIdx] = useState(0);
  const [totalFrames, setTotalFrames] = useState(0);
  const [isPlaying, setIsPlaying] = useState(false);
  const [playbackSpeed, setPlaybackSpeed] = useState(1500);
  const currentFrameMsg = useRef('');
  const loadingDump = useRef(false);
  const dumpNodes = useRef([]);
  const dumpEdges = useRef([]);

  const currentTree = `${structure}-${criteria}`;
  const criteriaLabel = criteria.toUpperCase();

  // Load Schema
  useEffect(() => {
    fetch('http://localhost:3001/api/schema')
      .then(r => r.json())
      .then(d => {
        setSchema(d);
      }).catch(()=>{});
  }, []);

  // ── Hover handlers ──────────────────────────────────────────
  const handleHover = useCallback((nodeId, e) => {
    if (hoverTimeout.current) clearTimeout(hoverTimeout.current);
    if (nodeId && e) {
      setHoveredId(nodeId);
      setTooltipPos({ x: e.clientX, y: e.clientY });
    } else {
      hoverTimeout.current = setTimeout(() => setHoveredId(null), 300);
    }
  }, []);
  const handleTooltipEnter = () => { if (hoverTimeout.current) clearTimeout(hoverTimeout.current); };
  const handleTooltipLeave = () => { hoverTimeout.current = setTimeout(() => setHoveredId(null), 200); };

  // ── Frame rendering ─────────────────────────────────────────
  const renderFrame = useCallback((idx) => {
    if (idx < 0 || idx >= recordedFrames.current.length) return;
    const frame = recordedFrames.current[idx];
    if (frame.msg) addLog({ msg: `[Step ${idx}] ` + frame.msg, type: 'blue' });
    const layouted = getLayoutedElements(frame.nodes, frame.edges);
    setNodes(layouted.nodes);
    setEdges(layouted.edges);
    setFrameIdx(idx);
    const hl = frame.nodes.find(n => n.data.highlight);
    setHighlightedId(hl ? (hl.data.isBTree ? hl.id : hl.data.id) : null);
  }, []);

  useEffect(() => {
    let iv = null;
    if (isPlaying) {
      if (frameIdx < totalFrames - 1) {
        iv = setTimeout(() => {
          const next = frameIdx + 1;
          renderFrame(next);
          if (next >= totalFrames - 1) {
            setIsPlaying(false);
            setTimeout(() => setHighlightedId(null), 1200);
          }
        }, playbackSpeed);
      } else {
        setIsPlaying(false);
        setTimeout(() => setHighlightedId(null), 1200);
      }
    }
    return () => clearTimeout(iv);
  }, [isPlaying, frameIdx, totalFrames, playbackSpeed, renderFrame]);

  // ── API helpers ─────────────────────────────────────────────
  const apiCall = async (endpoint, payload, method = 'POST') => {
    try {
      await fetch(`http://localhost:3001/api/${endpoint}`, {
        method,
        headers: { 'Content-Type': 'application/json' },
        body: method !== 'GET' ? JSON.stringify(payload) : undefined
      });
    } catch (e) {}
  };

  const refreshTree = () => {
    recordedFrames.current = [];
    setFrameIdx(0); setTotalFrames(0);
    apiCall('load_tree', { tree: currentTree });
  };

  const fetchUsers = () => {
    fetch('http://localhost:3001/api/users')
      .then(r => r.json())
      .then(d => {
        if (d.action === 'all_users') {
          const dict = {};
          d.users.forEach(u => dict[u.id] = u);
          setUsersDict(dict);
        }
      }).catch(()=>{});
  };

  useEffect(() => {
    ws.current = new WebSocket('ws://localhost:3001');
    ws.current.onopen = () => {
      addLog({ msg: 'Connected to Persistent Datar Engine', type: 'blue' });
      apiCall('set_active_tree', { tree: currentTree });
      fetchUsers();
      setTimeout(refreshTree, 500);
    };
    ws.current.onmessage = (ev) => {
      try { handleEngineEvent(JSON.parse(ev.data)); } catch (_) {}
    };
    return () => { if (ws.current) ws.current.close(); };
  }, [currentTree]);

  const handleEngineEvent = (data) => {
    if (data.action === 'all_users') {
      const d = {};
      data.users.forEach(u => d[u.id] = u);
      setUsersDict(d);
    } else if (data.action === 'step_msg') {
      currentFrameMsg.current = data.msg;
      if (data.ops !== undefined) {
        setStats(s => ({ ...s, lastOps: data.ops, totalOps: s.totalOps + 1 }));
      }
    } else if (data.action === 'tree_dump_start') {
      if (data.structure === currentTree) {
        loadingDump.current = true;
        dumpNodes.current = [];
        dumpEdges.current = [];
      }
    } else if (data.action === 'tree_node') {
      if (loadingDump.current && data.structure === currentTree) {
        if (data.structure.startsWith('b-tree')) {
          dumpNodes.current.push({
            id: String(data.page_id), type: 'custom',
            data: { isBTree: true, keys: data.keys, highlight: data.highlight, onHover: handleHover },
            position: { x: 0, y: 0 }
          });
          if (data.parent_page !== -1)
            dumpEdges.current.push({ id: `e-${data.parent_page}-${data.page_id}`, source: String(data.parent_page), target: String(data.page_id), animated: true });
        } else {
          dumpNodes.current.push({
            id: String(data.node), type: 'custom',
            data: { isBTree: false, id: data.node, key: data.key, color: data.color||'standard', criteriaLabel, highlight: data.highlight, onHover: handleHover },
            position: { x: 0, y: 0 }
          });
          if (data.parent !== -1)
            dumpEdges.current.push({ id: `e-${data.parent}-${data.node}`, source: String(data.parent), target: String(data.node), animated: true });
        }
      }
    } else if (data.action === 'tree_dump_end') {
      if (data.structure === currentTree && loadingDump.current) {
        loadingDump.current = false;
        recordedFrames.current.push({ msg: currentFrameMsg.current, nodes: [...dumpNodes.current], edges: [...dumpEdges.current] });
        currentFrameMsg.current = '';
        const newTotal = recordedFrames.current.length;
        setTotalFrames(newTotal);
        if (newTotal === 1) renderFrame(0);
      }
    } else if (data.action === 'user_inserted') {
      addLog({ msg: `✓ Saved Record ${data.id} | Ops: ${data.ops}`, type: '' });
      setStats(s => ({ ...s, inserts: s.inserts + 1, lastOps: data.ops }));
      setIsPlaying(true);
      fetchUsers();
    } else if (data.action === 'user_deleted') {
      addLog({ msg: `✗ Deleted Record ${data.id} | Ops: ${data.ops}`, type: 'red' });
      setStats(s => ({ ...s, deletes: s.deletes + 1, lastOps: data.ops }));
      setIsPlaying(true);
      fetchUsers();
    } else if (data.action === 'search_complete') {
      addLog({ msg: `🔍 Search key=${data.key} done | Ops: ${data.ops}`, type: 'blue' });
      setStats(s => ({ ...s, searches: s.searches + 1, lastOps: data.ops }));
      setIsPlaying(true);
    } else if (data.action === 'range_complete') {
      addLog({ msg: `📊 Range [${data.min}–${data.max}] done | Ops: ${data.ops}`, type: 'blue' });
      setIsPlaying(true);
    }
  };

  const addLog = ({msg, type}) => setLogs(p => [{msg, type}, ...p].slice(0, 60));

  const onNodesChange = useCallback((c) => setNodes(n => applyNodeChanges(c, n)), []);
  const onEdgesChange = useCallback((c) => setEdges(e => applyEdgeChanges(c, e)), []);

  // ── Action handlers ─────────────────────────────────────────
  const handleInsert = (e) => {
    e.preventDefault();
    if (!formState.id) return;
    apiCall('insert', { ...formState, id: parseInt(formState.id) });
    setFormState({ id: '' });
  };

  const handleDelete = () => {
    if (!deleteId) return;
    apiCall('delete', { id: parseInt(deleteId) });
    setDeleteId('');
  };

  const handleSearch = (e) => {
    e.preventDefault();
    if (!searchKey) return;
    apiCall('search', { key: parseInt(searchKey) });
    setSearchKey('');
  };

  const handleRangeQuery = (e) => {
    e.preventDefault();
    if (!rangeMin || !rangeMax) return;
    apiCall('range_query', { min: parseInt(rangeMin), max: parseInt(rangeMax) });
    setRangeMin(''); setRangeMax('');
  };

  const handleEditSubmit = async (e) => {
    e.preventDefault();
    if (!editingUser) return;
    await apiCall('delete', { id: parseInt(editingUser.id) });
    setTimeout(() => {
      apiCall('insert', { ...editingUser, id: parseInt(editingUser.id) });
      setEditingUser(null);
    }, 500);
  };

  const openEditMode = (uId) => {
    const user = usersDict[uId];
    if (user) {
      setEditingUser({...user});
      setHoveredId(null);
    }
  };

  const structColor = STRUCT_COLORS[structure] || '#fff';

  return (
    <div className="app-container">
      <div className="sidebar">
        <div className="header">
          <h1>Datar DBMS</h1>
          <p>Multi-Structure Visualizer</p>
        </div>

        {/* ── Structure / Criteria selectors ── */}
        <div className="control-panel">
          <h3>Active View</h3>
          <label style={{fontSize:'12px',color:'#94a3b8'}}>Data Structure:</label>
          <select value={structure} onChange={e => setStructure(e.target.value)}>
            <option value="rb-tree">Red-Black Tree</option>
            <option value="b-tree">B-Tree (Disk Pages)</option>
            <option value="bst">Binary Search Tree</option>
            <option value="binomial">Binomial Heap</option>
          </select>
          <label style={{fontSize:'12px',color:'#94a3b8',marginTop:'6px'}}>Sort By:</label>
          <select value={criteria} onChange={e => setCriteria(e.target.value)}>
            <option value="id">Primary ID</option>
            {schema.numericKeys.filter(k => k !== 'id').map(k => (
              <option key={k} value={k}>{k.toUpperCase()}</option>
            ))}
          </select>
        </div>

        {/* ── Analytics Dashboard ── */}
        <div className="control-panel" style={{borderColor: structColor + '44'}}>
          <h3 style={{color: structColor}}>📊 Performance Stats</h3>
          <div style={{display:'grid',gridTemplateColumns:'1fr 1fr',gap:'6px'}}>
            {[
              { label: 'Inserts', value: stats.inserts },
              { label: 'Deletes', value: stats.deletes },
              { label: 'Searches', value: stats.searches },
              { label: 'Last Op Count', value: stats.lastOps },
            ].map(s => (
              <div key={s.label} style={{background:'rgba(0,0,0,0.3)',borderRadius:'6px',padding:'6px',textAlign:'center'}}>
                <div style={{fontSize:'18px',fontWeight:'bold',color: structColor}}>{s.value}</div>
                <div style={{fontSize:'10px',color:'#94a3b8'}}>{s.label}</div>
              </div>
            ))}
          </div>
        </div>

        {/* ── Playback ── */}
        <div className="control-panel">
          <h3>Step Navigation</h3>
          <div style={{display:'flex',gap:'4px',marginBottom:'8px'}}>
            <button onClick={() => { setIsPlaying(false); if(frameIdx>0) renderFrame(frameIdx-1); }} style={{padding:'6px',flex:1}}>&lt; Prev</button>
            <button onClick={() => setIsPlaying(!isPlaying)} style={{padding:'6px',flex:1,background:isPlaying?'#ef4444':'#10b981'}}>{isPlaying?'Pause':'Play'}</button>
            <button onClick={() => { setIsPlaying(false); if(frameIdx<totalFrames-1) renderFrame(frameIdx+1); }} style={{padding:'6px',flex:1}}>Next &gt;</button>
          </div>
          <div style={{display:'flex',alignItems:'center',gap:'8px'}}>
            <input type="range" min="0" max={Math.max(0,totalFrames-1)} value={frameIdx} onChange={e => { setIsPlaying(false); renderFrame(parseInt(e.target.value)); }} style={{flexGrow:1}} />
            <span style={{fontSize:'11px'}}>{frameIdx}/{Math.max(0,totalFrames-1)}</span>
          </div>
          <div style={{display:'flex',justifyContent:'space-between',alignItems:'center',marginTop:'6px'}}>
            <span style={{fontSize:'10px'}}>Speed:</span>
            <select value={playbackSpeed} onChange={e => setPlaybackSpeed(parseInt(e.target.value))} style={{width:'90px',padding:'2px',fontSize:'10px'}}>
              <option value={2000}>Very Slow</option>
              <option value={1500}>Slow</option>
              <option value={800}>Normal</option>
              <option value={300}>Fast</option>
            </select>
          </div>
        </div>

        {/* ── Insert / Edit Panel ── */}
        {!editingUser ? (
          <form className="control-panel" onSubmit={handleInsert}>
            <h3>➕ Insert Record</h3>
            <div className="row">
              <input type="number" placeholder="ID" value={formState.id} onChange={e=>setFormState({...formState, id: e.target.value})} required />
            </div>
            {schema.numericKeys.filter(k => k !== 'id').map(k => (
              <input key={k} type="number" placeholder={`${k.toUpperCase()} (Number)`} value={formState[k] || ''} onChange={e=>setFormState({...formState, [k]: e.target.value})} required />
            ))}
            {schema.textKeys.map(k => (
              <input key={k} type="text" placeholder={`${k.toUpperCase()} (Text)`} value={formState[k] || ''} onChange={e=>setFormState({...formState, [k]: e.target.value})} required />
            ))}
            <button type="submit">Commit to DB</button>
          </form>
        ) : (
          <form className="control-panel" onSubmit={handleEditSubmit} style={{borderColor: '#f59e0b', boxShadow: '0 0 10px rgba(245, 158, 11, 0.2)'}}>
            <div style={{display:'flex',justifyContent:'space-between',alignItems:'center',marginBottom:'4px'}}>
              <h3 style={{color:'#f59e0b', margin: 0}}>✏️ Edit ID {editingUser.id}</h3>
              <button type="button" onClick={() => setEditingUser(null)} style={{background:'transparent',padding:'2px 6px',width:'auto',color:'#94a3b8',fontSize:'12px',boxShadow:'none'}}>✕ Cancel</button>
            </div>
            {schema.numericKeys.filter(k => k !== 'id').map(k => (
              <input key={k} type="number" placeholder={`${k.toUpperCase()} (Number)`} value={editingUser[k] || ''} onChange={e=>setEditingUser({...editingUser, [k]: e.target.value})} required />
            ))}
            {schema.textKeys.map(k => (
              <input key={k} type="text" placeholder={`${k.toUpperCase()} (Text)`} value={editingUser[k] || ''} onChange={e=>setEditingUser({...editingUser, [k]: e.target.value})} required />
            ))}
            <button type="submit" style={{background:'linear-gradient(135deg,#f59e0b,#d97706)'}}>💾 Save Changes</button>
          </form>
        )}

        {/* ── Delete Panel ── */}
        <form className="control-panel" onSubmit={(e) => { e.preventDefault(); handleDelete(); }}>
          <h3>🗑️ Delete Record</h3>
          <div className="row">
            <input type="number" placeholder="Record ID" value={deleteId} onChange={e=>setDeleteId(e.target.value)} required />
            <button type="submit" className="secondary" style={{background:'#ef4444', flex:'0 0 auto', width:'80px'}}>Delete</button>
          </div>
        </form>

        {/* ── Search Panel ── */}
        <form className="control-panel" onSubmit={handleSearch}>
          <h3>🔍 Visual Search</h3>
          <div className="row">
            <input type="number" placeholder="Search Key (e.g. ID)" value={searchKey} onChange={e=>setSearchKey(e.target.value)} required />
            <button type="submit" style={{flex:'0 0 auto', width:'80px'}}>Find</button>
          </div>
        </form>

        {/* ── Range Query Panel ── */}
        <form className="control-panel" onSubmit={handleRangeQuery}>
          <h3>📊 B-Tree Range</h3>
          <div className="row">
            <input type="number" placeholder="Min" value={rangeMin} onChange={e=>setRangeMin(e.target.value)} required />
            <input type="number" placeholder="Max" value={rangeMax} onChange={e=>setRangeMax(e.target.value)} required />
          </div>
          <button type="submit" style={{background:'linear-gradient(135deg,#10b981,#059669)', marginTop: '4px'}}>Run Range Query</button>
        </form>

        {/* ── Event Log ── */}
        <div className="events-log">
          {logs.map((log, i) => (
            <div key={i} className={`log-entry ${log.type}`}>{log.msg}</div>
          ))}
        </div>
      </div>

      {/* ── Flow Canvas ── */}
      <div className="flow-container">
        <ReactFlowProvider>
          <FlowCanvas nodes={nodes} edges={edges}
            onNodesChange={onNodesChange} onEdgesChange={onEdgesChange}
            highlightedId={highlightedId} />
        </ReactFlowProvider>

        {/* Hover Tooltip */}
        {hoveredId && usersDict[hoveredId] && (
          <div style={{position:'fixed',left:tooltipPos.x+15,top:tooltipPos.y+15,background:'rgba(15,23,42,0.97)',backdropFilter:'blur(10px)',border:'1px solid #38bdf8',borderRadius:'10px',padding:'14px',boxShadow:'0 10px 30px rgba(0,0,0,0.6)',zIndex:100,pointerEvents:'auto',color:'white',minWidth:'210px'}}
               onMouseEnter={handleTooltipEnter} onMouseLeave={handleTooltipLeave}>
            <div style={{display:'flex',justifyContent:'space-between',borderBottom:'1px solid rgba(255,255,255,0.1)',paddingBottom:'8px',marginBottom:'8px'}}>
              <h4 style={{margin:0,color:'#38bdf8'}}>Record ID: {hoveredId}</h4>
              <button onClick={() => openEditMode(hoveredId)} style={{padding:'2px 10px',fontSize:'11px',background:'#f59e0b',boxShadow:'none',width:'auto'}}>EDIT</button>
            </div>
            <div style={{fontSize:'12px',display:'flex',flexDirection:'column',gap:'5px'}}>
              {schema.textKeys.map(k => (
                <div key={k}><span style={{color:'#94a3b8',textTransform:'capitalize'}}>{k}:</span> {usersDict[hoveredId][k]}</div>
              ))}
              {schema.numericKeys.map(k => (
                <div key={k}><span style={{color:'#94a3b8',textTransform:'capitalize'}}>{k}:</span> {usersDict[hoveredId][k]}</div>
              ))}
            </div>
          </div>
        )}
      </div>
    </div>
  );
}
