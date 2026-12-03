// Pure personality FSM. Rendering, snow physics and persistence belong to the host.
function clamp(value, low, high) { return Math.max(low, Math.min(high, value)); }
function number(value, fallback) { return typeof value === "number" && isFinite(value) ? value : fallback; }
function stageFor(state) {
    var thresholds = state.config.thresholds;
    for (var i = 0; i < thresholds.length; ++i)
        if (state.irritation <= thresholds[i]) return i + 1;
    return 5;
}
function create(config, saved) {
    saved = saved && typeof saved === "object" ? saved : {};
    var state = {
        irritation: clamp(number(saved.irritation, 0), 0, 100), stage: 1,
        action: "work", actionRemaining: 0, pending: null,
        memory: {thefts: 0, strikes: 0, departures: 0, fulfilled: 0, threats: []},
        lastTheftAt: number(saved.lastTheftAt, -1e9),
        lastSpeechAt: number(saved.lastSpeechAt, -1e9),
        lastActionAt: number(saved.lastActionAt, -1e9),
        reconciledAt: number(saved.reconciledAt, -1e9),
        nextIdleAt: number(saved.nextIdleAt, 0), recent: []
    };
    Object.defineProperty(state, "config", {value: config, enumerable: false});
    if (saved.memory && typeof saved.memory === "object") {
        for (var key of ["thefts", "strikes", "departures", "fulfilled"])
            state.memory[key] = Math.floor(clamp(number(saved.memory[key], 0), 0, 1e9));
        if (Array.isArray(saved.memory.threats)) state.memory.threats = saved.memory.threats.slice(-100).filter(function(t) {
            return t && typeof t.id === "string" && !!threatById(state, t.id);
        }).map(function(t) { return {id:t.id, promisedAt:number(t.promisedAt,0), fulfilledAt:number(t.fulfilledAt,0)}; });
    }
    if (config.actions[saved.action] && saved.action !== "work") {
        state.action = saved.action;
        state.actionRemaining = clamp(number(saved.actionRemaining, 0), 0, config.actions[saved.action].duration[1]);
    }
    if (saved.pending && threatById(state, saved.pending.id)) {
        var threat = threatById(state, saved.pending.id);
        state.pending = {id: threat.id, remaining: Math.floor(clamp(number(saved.pending.remaining, threat.count), 0, threat.count)), trigger: threat.trigger};
    }
    if (Array.isArray(saved.recent)) state.recent = saved.recent.filter(function(t) { return typeof t === "string"; }).slice(-config.recentCount);
    state.stage = stageFor(state);
    return state;
}
function snapshot(state) { return JSON.parse(JSON.stringify(state)); }
function threatById(state, id) {
    for (var threat of state.config.threats) if (threat.id === id) return threat;
    return null;
}
function random(rng) { return clamp(number((rng || Math.random)(), 0.5), 0, 0.99999999); }
function choose(values, rng) { return values[Math.floor(random(rng) * values.length)]; }
function phrase(state, values, now, rng, force) {
    if (!values || !values.length || (!force && now - state.lastSpeechAt < state.config.speechCooldown)) return null;
    var candidates = values.filter(function(t) {return state.recent.indexOf(t) < 0;});
    if (!candidates.length) candidates = values.filter(function(t) {return t !== state.recent[state.recent.length - 1];});
    var text = choose(candidates.length ? candidates : values, rng);
    state.recent.push(text);
    state.recent = state.recent.slice(-state.config.recentCount);
    state.lastSpeechAt = now;
    return text;
}
function actionEvent(state, name, now, rng, fulfilled) {
    var spec = state.config.actions[name];
    if (!spec || state.action !== "work") return null;
    state.action = name;
    state.actionRemaining = spec.duration[0] + random(rng) * (spec.duration[1] - spec.duration[0]);
    state.lastActionAt = now;
    if (name === "strike") state.memory.strikes++;
    if (name === "home") state.memory.departures++;
    if (fulfilled) {
        state.memory.fulfilled++;
        for (var i = state.memory.threats.length - 1; i >= 0; --i) {
            if (!state.memory.threats[i].fulfilledAt && state.memory.threats[i].id === fulfilled) {
                state.memory.threats[i].fulfilledAt = now; break;
            }
        }
        state.pending = null;
    }
    return {action:name, duration:state.actionRemaining, speech:phrase(state,spec.start,now,rng,true)};
}
function fulfill(state, now, rng) {
    if (!state.pending || state.pending.remaining > 0 || state.action !== "work") return null;
    var threat = threatById(state,state.pending.id);
    return actionEvent(state,threat.action,now,rng,threat.id);
}
function issueThreat(state, now, rng) {
    if (state.pending || now - state.lastSpeechAt < state.config.speechCooldown) return null;
    var candidates = state.config.threats.filter(function(t) {return state.recent.indexOf(t.speech) < 0;});
    var threat = choose(candidates.length ? candidates : state.config.threats,rng);
    state.pending = {id:threat.id,remaining:threat.count,trigger:threat.trigger};
    state.memory.threats.push({id:threat.id,promisedAt:now,fulfilledAt:0});
    state.memory.threats = state.memory.threats.slice(-100);
    return {speech:phrase(state,[threat.speech],now,rng,true),threat:threat.id};
}
function steal(state, now, rng) {
    now = number(now,0);
    state.memory.thefts++;
    var repeated = now - state.reconciledAt < state.config.repeatWindow || now - state.lastTheftAt < state.config.rapidWindow;
    state.irritation = clamp(state.irritation + state.config.theftIncrease * (repeated ? state.config.repeatMultiplier : 1),0,100);
    state.lastTheftAt = now;
    state.stage = stageFor(state);
    if (state.pending) {
        if (state.pending.trigger === "theft") state.pending.remaining = Math.max(0,state.pending.remaining - 1);
        var promised = fulfill(state,now,rng);
        if (promised) return promised;
        // No random behaviour is allowed to replace an outstanding promise.
        return {speech:phrase(state,state.config.stages[String(Math.min(3,state.stage))],now,rng,false)};
    }
    if (state.action !== "work") return {speech:phrase(state,state.config.actions[state.action].start,now,rng,false)};
    if (state.stage === 4) return issueThreat(state,now,rng);
    if (state.stage === 5) return actionEvent(state,choose(state.config.randomActions,rng),now,rng,false);
    var lines = state.config.stages[String(state.stage)];
    if (random(rng) < state.config.rareProbability) lines = state.config.rare;
    return {speech:phrase(state,lines,now,rng,state.memory.thefts === 1),agitated:state.stage >= 3};
}
function approached(state, now, rng) {
    if (!state.pending || state.pending.trigger !== "approach") return null;
    state.pending.remaining = 0;
    return fulfill(state,number(now,0),rng);
}
function tick(state, dt, now, rng) {
    dt = clamp(number(dt,0),0,60); now = number(now,0);
    if (now - state.lastTheftAt > state.config.forgiveDelay) {
        var before = state.irritation;
        state.irritation = Math.max(0,state.irritation - dt * state.config.decayPerSecond);
        if (before > state.config.thresholds[0] && state.irritation <= state.config.thresholds[0]) state.reconciledAt = now;
        state.stage = stageFor(state);
    }
    if (state.action !== "work") {
        state.actionRemaining = Math.max(0,state.actionRemaining - dt);
        if (state.actionRemaining > 0) return null;
        var finished = state.action;
        state.action = "work";
        var promised = fulfill(state,now,rng);
        if (promised) return promised;
        state.reconciledAt = now;
        state.lastActionAt = now;
        return {action:"work",duration:0,speech:phrase(state,state.config.actions[finished].return,now,rng,true)};
    }
    var pendingEvent = fulfill(state,now,rng);
    if (pendingEvent) return pendingEvent;
    if (state.pending) return null;
    if (state.stage === 5 && now - state.lastActionAt >= state.config.actionCooldown)
        return actionEvent(state,choose(state.config.randomActions,rng),now,rng,false);
    if (state.stage === 4) return issueThreat(state,now,rng);
    if (now < state.nextIdleAt || now - state.lastSpeechAt < state.config.speechCooldown) return null;
    state.nextIdleAt = now + state.config.idleInterval[0] + random(rng) * (state.config.idleInterval[1] - state.config.idleInterval[0]);
    var lines = random(rng) < state.config.rareProbability ? state.config.rare : state.config.stages[String(Math.min(3,state.stage))];
    return {speech:phrase(state,lines,now,rng,false),agitated:state.stage >= 3};
}
