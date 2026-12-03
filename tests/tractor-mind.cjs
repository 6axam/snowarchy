const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const base = path.resolve(__dirname, '../service/backend');
const mind = vm.createContext({});
vm.runInContext(fs.readFileSync(path.join(base, 'TractorMind.js'), 'utf8'), mind);
const original = JSON.parse(fs.readFileSync(path.join(base,'tractor-personality.json')));
const clone = () => JSON.parse(JSON.stringify(original));
const zero = () => 0;
const half = () => 0.5;
function test(name, run) { run(); console.log('ok', name); }
test('stage boundaries including fractional irritation', () => {
    for (const [level,stage] of [[0,1],[20,1],[20.1,2],[40,2],[40.1,3],[60,3],[60.1,4],[80,4],[80.1,5],[100,5]]) {
        assert.equal(mind.create(clone(),{irritation:level}).stage,stage);
    }
});
test('first theft talks and exact speech cannot immediately repeat', () => {
    const s=mind.create(clone());
    const a=mind.steal(s,100,half);
    const b=mind.steal(s,110,half);
    assert.ok(a.speech); assert.ok(b.speech); assert.notEqual(a.speech,b.speech);
    assert.equal(s.memory.thefts,2);
});
test('two-theft promise counts only future thefts and survives high irritation', () => {
    const c=clone();c.threats=[c.threats.find(t=>t.id==='homeTwice')];
    const s=mind.create(c,{irritation:62});
    mind.tick(s,0,100,zero); assert.equal(s.pending.id,'homeTwice');
    assert.equal(s.pending.remaining,2);
    mind.steal(s,104,zero); assert.equal(s.pending.remaining,1); assert.equal(s.action,'work');
    const e=mind.steal(s,108,zero); assert.equal(e.action,'home');assert.equal(s.pending,null);
    assert.equal(s.memory.fulfilled,1);assert.equal(s.memory.departures,1);
    assert.equal(s.memory.threats[0].fulfilledAt,108);
});
test('quiet forgiveness never cancels a promise', () => {
    const c=clone();c.threats=[c.threats[0]];
    const s=mind.create(c,{irritation:70});mind.tick(s,0,100,zero);
    for (let t=101;t<301;t++) mind.tick(s,1,t,zero);
    assert.equal(s.irritation,0); assert.equal(s.pending.id,'motor');
    assert.equal(mind.steal(s,302,zero).action,'engineOff');
});
test('approach-trigger promise is not executed by theft', () => {
    const c=clone();c.threats=[c.threats.find(t=>t.id==='avoid')];
    const s=mind.create(c,{irritation:62});mind.tick(s,0,100,zero);
    mind.steal(s,104,zero);assert.equal(s.action,'work');
    assert.equal(mind.approached(s,105,zero).action,'avoid');
});
test('pending obligation waits for current action then precedes recovery', () => {
    const c=clone();const s=mind.create(c,{irritation:70,action:'lunch',actionRemaining:4,pending:{id:'motor',remaining:1}});
    mind.steal(s,100,zero); assert.equal(s.action,'lunch');assert.equal(s.pending.remaining,0);
    const e=mind.tick(s,4,104,zero);assert.equal(e.action,'engineOff');assert.equal(s.pending,null);
});
test('active state never overlaps random actions; return has recovery speech', () => {
    const s=mind.create(clone(),{irritation:100});const first=mind.steal(s,100,zero);
    const action=s.action;mind.steal(s,103,half);assert.equal(s.action,action);
    const e=mind.tick(s,first.duration,100+first.duration,zero);
    assert.equal(e.action,'work');assert.ok(e.speech);assert.equal(s.action,'work');
    assert.equal(mind.tick(s,.1,100+first.duration+.1,zero),null);
});
test('reoffending after reconciliation grows irritation faster', () => {
    const plain=mind.create(clone());const repeat=mind.create(clone(),{reconciledAt:99});
    mind.steal(plain,100,half);mind.steal(repeat,100,half);
    assert.ok(repeat.irritation>plain.irritation);
});
test('snapshot roundtrip restores memory, remaining action and promised count', () => {
    const s=mind.create(clone(),{irritation:71,action:'lunch',actionRemaining:7,pending:{id:'homeTwice',remaining:1},memory:{thefts:8,strikes:2,departures:1,fulfilled:3}});
    const snapshot=mind.snapshot(s);assert.equal(snapshot.config,undefined);
    const restored=mind.create(clone(),snapshot);
    assert.equal(restored.action,'lunch');assert.equal(restored.actionRemaining,7);
    assert.equal(restored.pending.remaining,1);assert.equal(restored.memory.thefts,8);
    assert.equal(restored.memory.strikes,2);
    const safe=mind.create(clone(),{irritation:Infinity,action:'bad',pending:{id:'bad'},memory:{thefts:-5}});
    assert.equal(safe.irritation,0);assert.equal(safe.action,'work');assert.equal(safe.pending,null);assert.equal(safe.memory.thefts,0);
});
test('all configured actions and threats are reachable and have recovery lines', () => {
    const c=clone();
    assert.equal(c.threats.length,15);
    for (const t of c.threats) assert.ok(c.actions[t.action]);
    for (const [name,a] of Object.entries(c.actions)) {
        assert.ok(a.duration[0]>0 && a.duration[1]>=a.duration[0],name);
        assert.ok(a.start.length && a.return.length,name);
    }
    assert.ok(c.rareProbability>=.001 && c.rareProbability<=.01);
});
