document.querySelector('#logOutBtn').addEventListener('click', async() => {
    try {
        const res = await fetch('/logout', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' }
        });
        const data = await res.json();
    
        if (data.success) {
          // 登出成功，跳回登入頁
          window.location.href = '/login.html';
        } else {
          alert('登出失敗，請再試一次');
        }
      } catch (err) {
        console.error('登出錯誤：', err);
      }
})

document.querySelector('#addChatBtn')?.addEventListener('click', async (e) => {
    const chatname = document.querySelector('#chatName').value;

    const res = await fetch('/addChat', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({chatname})
    });

    const data = await res.json();
    alert(data.message);
    if(data.success) {
        location.reload();
    }
})

// 取得聊天室列表
async function loadRooms() {
    const res = await fetch('/rooms');
    const rooms = await res.json();
    const ul = document.querySelector('#roomList');
    rooms.forEach(room => {
      const li = document.createElement('li');
      const btn = document.createElement('button');
      btn.textContent = room;
      btn.addEventListener('click', () => enterRoom(room));
      li.appendChild(btn);
      ul.appendChild(li);
    });
}
loadRooms();

  
// 進入聊天室
function enterRoom(roomName) {
// const username = prompt('請輸入你的名字');
    const res = fetch('/username')
        .then(res => res.json())
        .then(data => {
            // const username = data['username'];
            const username = data.username;
            console.log(username);
            if (username === null) {
                console.log('please login');
                return;
            }
            // 顯示聊天室畫面
            document.body.innerHTML = `
            <h1>聊天室: ${roomName}</h1>
            <ul id="chatList"></ul>
            <input id="msgInput" placeholder="輸入訊息"/>
            <button id="sendBtn">送出</button>
            <button id="exitRoomBtn">離開房間</button>
            <ul id="chatMembers"></ul>
            `;
        
        let ws = new WebSocket("ws://localhost:9000");

        // 建立連線成功時
        ws.onopen = () => {
            console.log("✅ WebSocket connected!");
            ws.send(JSON.stringify({
                event: "joinRoom",
                username,
                roomName
            }));
        };

        // 收到訊息時
        ws.onmessage = (e) => {
            console.log('on ws message');
            const data = JSON.parse(e.data);
            if (data.event === "receiveMessage") {
                const msg = data.data;
                const li = document.createElement('li');
                li.textContent = `${msg.username}: ${msg.message}`;
                document.querySelector('#chatList').appendChild(li);
            } else if (data.event === "chatHistory") {
                const msg = data.data;
                msg.forEach(msg => {
                    const li = document.createElement('li');
                    li.textContent = `${msg.username}: ${msg.message}`;
                    chatList.appendChild(li);
                })
                console.log('get chat history');
            } else if (data.event === "roomMembers") {
                console.log('get room members');
                const members = data.data;
                document.getElementById('chatMembers').innerHTML = members.map(name => `<li>${name}</li>`).join('');
            }
        };

            // const socket = io();
        
            // // 取得成員名單
            // socket.on('roomMembers', (members) => {
            //     console.log('聊天室成員：', members);
            //     document.getElementById('chatMembers').innerHTML =
            //       members.map(name => `<li>${name}</li>`).join('');
            // });
        
            // // 顯示歷史訊息
            // socket.on('chatHistory', (messages) => {
            // const chatList = document.querySelector('#chatList');
            // messages.forEach(msg => {
            //     const li = document.createElement('li');
            //     li.textContent = `${msg.username}: ${msg.message}`;
            //     chatList.appendChild(li);
            // });
            // });
        
            // // 加入房間
            // socket.emit('joinRoom', {roomName, username});

            // // 收訊息
            // socket.on('receiveMessage', (msg) => {
            //     const li = document.createElement('li');
            //     li.textContent = `${msg.username}: ${msg.message}`;
            //     document.querySelector('#chatList').appendChild(li);
            // });
        
            // 送訊息
            document.querySelector('#sendBtn').addEventListener('click', () => {
                const message = document.querySelector('#msgInput').value;
                if (!message) return;
                ws.send(JSON.stringify({
                        event: "sendMessage",
                        username,
                        roomName,
                        message
                }));
                document.querySelector('#msgInput').value = '';
            });
            
            // 離開房間
            document.querySelector('#exitRoomBtn').addEventListener('click', () => {
                ws.send(JSON.stringify({
                        event: "exitRoom",
                        username,
                        roomName
                }));
                window.location.href = '/chat.html';
            });
        })
        .catch(err => {
            console.error('Error fetching session:', err);
        });
}
  