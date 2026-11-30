"use strict";
Module.canvas = document.getElementById("canvas");
Module.print = (text) => console.log(text);
Module.printErr = (text) => console.log(text);
class NetSignaling {
    constructor(url) {
        this.url = url;
        setTimeout(() => this.onopen?.(), 0);
    }
    close() {
        this.events?.close();
        this.events = undefined;
    }
    subscribe(topic) {
        console.log("net subscribe", topic);
        this.events = new EventSource(this.url + topic);
        this.events.onerror = () => this.onerror?.();
        this.events.onmessage = (event) => {
            console.log("net onmessage");
            this.events?.close();
            this.events = undefined;
            this.onmessage?.(event.data);
        };
    }
    publish(topic, data) {
        console.log("net publish", topic);
        fetch(this.url + topic, {
            method: "POST",
            body: data,
        });
    }
}
class Net {
    constructor() {
        this.state = 0 /* NetState.DISCONNECTED */;
        this.rq = [];
        this.uq = [];
        this.timeout = 0;
    }
    createPc() {
        console.log("net create peer");
        const pc = new RTCPeerConnection(Net.rtcConfig);
        pc.onconnectionstatechange = () => {
            switch (pc.connectionState) {
                case "disconnected":
                case "failed":
                case "closed":
                    this.disconnect();
                    break;
            }
        };
        return pc;
    }
    setupChannels() {
        if (!this.rc || !this.uc) {
            return;
        }
        console.log("net channels setup");
        this.rc.binaryType = "arraybuffer";
        this.uc.binaryType = "arraybuffer";
        const onopen = () => {
            if (this.state == 1 /* NetState.CONNECTING */ && this.rc?.readyState === "open" && this.uc?.readyState === "open") {
                console.log("net channels open");
                clearTimeout(this.timeout);
                this.state = 2 /* NetState.CONNECTED */;
                this.signaling?.close();
                this.signaling = undefined;
            }
        };
        this.rc.onopen = onopen;
        this.uc.onopen = onopen;
        this.rc.onmessage = (e) => this.rq.push(new Uint8Array(e.data));
        this.uc.onmessage = (e) => this.uq.push(new Uint8Array(e.data));
        onopen();
    }
    waitIceCandidates(pc) {
        return new Promise((resolve) => {
            if (pc.iceGatheringState === "complete") {
                console.log("net ice complete");
                resolve();
                return;
            }
            let timeout = setTimeout(() => {
                console.log("net ice timeout");
                pc.onicecandidate = null;
                resolve();
            }, Net.iceTimeout);
            pc.onicecandidate = (e) => {
                if (e.candidate) {
                    if (e.candidate.type === "srflx") {
                        console.log("net ice srflx");
                        clearTimeout(timeout);
                        timeout = setTimeout(() => {
                            console.log("net ice srflx timeout");
                            pc.onicecandidate = null;
                            resolve();
                        }, Net.iceSrflxTimeout);
                    }
                }
                else {
                    console.log("net ice complete");
                    clearTimeout(timeout);
                    pc.onicecandidate = null;
                    resolve();
                }
            };
        });
    }
    setTimeout(text) {
        clearTimeout(this.timeout);
        this.timeout = setTimeout(() => {
            console.log(text);
            this.disconnect();
        }, Net.signalingTimeout);
    }
    init() { }
    quit() {
        this.disconnect();
    }
    disconnect() {
        console.log("net disconnect");
        clearTimeout(this.timeout);
        this.signaling?.close();
        this.signaling = undefined;
        this.pc?.close();
        this.pc = undefined;
        this.rq = [];
        this.uq = [];
        this.state = 0 /* NetState.DISCONNECTED */;
    }
    server(address, port) {
        console.log("net server");
        this.state = 1 /* NetState.CONNECTING */;
        const room = encodeURIComponent(UTF8ToString(address) || Net.defaultRoomName);
        const pc = this.createPc();
        this.pc = pc;
        pc.ondatachannel = (e) => {
            if (e.channel.label === "reliable") {
                this.rc = e.channel;
            }
            if (e.channel.label === "unreliable") {
                this.uc = e.channel;
            }
            this.setupChannels();
        };
        const signaling = new NetSignaling(Net.signalingUrl);
        signaling.onerror = () => this.disconnect();
        signaling.onopen = () => signaling.subscribe(`${room}/offer`);
        signaling.onmessage = async (data) => {
            const offerMessage = JSON.parse(data);
            await pc.setRemoteDescription(offerMessage.desc);
            const answer = await pc.createAnswer();
            await pc.setLocalDescription(answer);
            await this.waitIceCandidates(pc);
            if (!pc.localDescription) {
                console.log("net no local desc");
                this.disconnect();
                return;
            }
            this.setTimeout("net signaling timeout");
            const answerMessage = JSON.stringify({ id: offerMessage.id, desc: pc.localDescription });
            signaling.publish(`${room}/answer`, answerMessage);
        };
        this.signaling = signaling;
    }
    client(address, port) {
        console.log("net client");
        this.state = 1 /* NetState.CONNECTING */;
        const room = encodeURIComponent(UTF8ToString(address) || Net.defaultRoomName);
        const id = Math.random().toString(36).slice(2, 10);
        const pc = this.createPc();
        this.pc = pc;
        this.rc = pc.createDataChannel("reliable", { ordered: true });
        this.uc = pc.createDataChannel("unreliable", { ordered: false, maxRetransmits: 0 });
        this.setupChannels();
        const signaling = new NetSignaling(Net.signalingUrl);
        signaling.onerror = () => this.disconnect();
        signaling.onopen = async () => {
            signaling.subscribe(`${room}/answer`);
            const offer = await pc.createOffer();
            await pc.setLocalDescription(offer);
            await this.waitIceCandidates(pc);
            if (!pc.localDescription) {
                console.log("net no local desc");
                this.disconnect();
                return;
            }
            this.setTimeout("net signaling timeout");
            const offerMessage = JSON.stringify({ id, desc: pc.localDescription });
            signaling.publish(`${room}/offer`, offerMessage);
        };
        signaling.onmessage = async (data) => {
            const answerMessage = JSON.parse(data);
            if (answerMessage.id !== id || pc.signalingState !== "have-local-offer") {
                return;
            }
            this.setTimeout("net channels timeout");
            await pc.setRemoteDescription(answerMessage.desc);
        };
        this.signaling = signaling;
    }
    update() {
        return net.state;
    }
    send_stream(data, size) {
        if (this.rc?.readyState !== "open") {
            return 0;
        }
        if (size !== 0) {
            size = Math.min(size, Net.maxPacketSize);
            this.rc?.send(HEAPU8.subarray(data, data + size));
        }
        return size;
    }
    recv_stream(data, size) {
        let received = 0;
        while (received < size && this.rq.length > 0) {
            const packet = this.rq[0];
            const remain = size - received;
            if (packet.byteLength <= remain) {
                HEAPU8.set(packet, data + received);
                received += packet.byteLength;
                this.rq.shift();
            }
            else {
                HEAPU8.set(packet.subarray(0, remain), data + received);
                this.rq[0] = packet.subarray(remain);
                received += remain;
            }
        }
        return received;
    }
    send_datagram(data, size) {
        if (this.uc?.readyState !== "open") {
            return 0;
        }
        if (size !== 0) {
            this.uc?.send(HEAPU8.subarray(data, data + size));
        }
        return size;
    }
    recv_datagram(data, size) {
        const packet = this.uq.shift();
        if (!packet) {
            return 0;
        }
        const received = Math.min(packet.length, size);
        HEAPU8.set(packet.subarray(0, received), data);
        return received;
    }
}
Net.rtcConfig = {
    iceServers: [
        { urls: "stun:stun.l.google.com:19302" },
        { urls: "stun:stun.cloudflare.com:3478" },
        { urls: "stun:global.stun.twilio.com:3478" },
        { urls: "stun:stun.relay.metered.ca:80" },
    ],
};
Net.iceTimeout = 2000;
Net.iceSrflxTimeout = 500;
Net.signalingTimeout = 5000;
Net.defaultRoomName = "lobby";
Net.signalingUrl = "https://makryl.com/myaownes/api/rooms/";
Net.maxPacketSize = 16384;
const net = new Net();
