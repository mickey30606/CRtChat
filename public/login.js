var ws

// 監聽 click 事件
document.querySelector('#connect')?.addEventListener('click', (e) => {
    console.log('[click connect]')
    connect()
})

document.querySelector('#disconnect')?.addEventListener('click', (e) => {
    console.log('[click disconnect]')
    disconnect()
})

document.querySelector('#sendBtn')?.addEventListener('click', (e) => {
    const msg = document.querySelector('#sendMsg')
    sendMessage(msg?.value)
})

document.querySelector('#login')?.addEventListener('click', async (e) => {
    const username = document.querySelector('#userName').value;
    const password = document.querySelector('#userPassword').value;

    const res = await fetch('/login', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({username, password})
    });

    const data = await res.json();
    alert(data.message);
    if (data.success) {
        // go to chat page
        window.location.href = "/chat.html"
    }
})

document.querySelector('#register')?.addEventListener('click', (e) => {
    console.log('register')
    window.location.href = "register.html"
})

function connect() {
    // Create WebSocket connection
    ws = new WebSocket('ws://localhost:8080')
    // 在開啟連線時執行
    ws.onopen = () => console.log('[open connection]')
}

function disconnect() {
    ws.close()
    // 在關閉連線時執行
    ws.onclose = () => console.log('[close connection]')
}

