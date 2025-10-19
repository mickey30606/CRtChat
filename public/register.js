document.querySelector('#register').addEventListener('click', async (e) => {

    const username = document.querySelector('#userName').value;
    const password = document.querySelector('#userPassword').value;
    const confirmPassword = document.querySelector('#confirmUserPassword').value

    if (password === confirmPassword) {
        const res = await fetch('/register', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ username, password })
        });

        const data = await res.json();
        alert(data.message);
        if(data.success) {
            window.location.href = '/login';
        }
    } else {
        alert ('password is different !!!')
    }
})