/*Variables*/
const homebtn = document.getElementById("homepg-btn");
const hometxt = document.getElementById("home-txt");


const signUpbtn = document.getElementById("signuppg-btn");
const signupForm = document.getElementById("signup-form");

const loginbtn = document.getElementById("loginpg-btn");
const logoutbtn = document.getElementById("logout-btn");
const loginForm = document.getElementById("login-form");

const adminLoginForm = document.getElementById("admin-login-form");

const uploadpgbtn = document.getElementById("uploadpg-btn");
const uploadForm = document.getElementById("upload-form");
const imgView = document.getElementById("img-view");
const memeImg = document.getElementById("meme-img");
const dropArea = document.getElementById("drop-area");

const cartbtn = document.getElementById("cartpg-btn");
const memeList = document.getElementById("meme-list");
const headBar = document.querySelector("bar");

if (logoutbtn)
{
	logoutbtn.addEventListener("click", async () => {
		const res = await fetch("/api/logout", {
			method: "POST",
			credentials: "include"
		});

		if (res.ok) {
			window.location.href = "/";
		}
	});
}

document.addEventListener("click", (event) => {
    const addCartbtn = event.target.closest("addtoCart-btn");
    if(addCartbtn) {
        addtoCartClick(addCartbtn);
        return;
    } 
    const removebtn = event.target.closest("removememe-btn");
    if(removebtn) {
        removeMeme(removebtn);
    }
});

document.addEventListener("click", async (event) => {
    const addBtn = event.target.closest(".addToCart-btn");
    if (addBtn) {
        addToCart(addBtn.dataset.id, addBtn);
        return;
    }

    const removeBtn = event.target.closest(".removememe-btn");
    if (removeBtn) {
        const res = await fetch(`/api/cart/${encodeURIComponent(removeBtn.dataset.id)}`, {
            method: "DELETE",
            credentials: "include"
        });
        if (res.ok) removeBtn.closest(".cart-row")?.remove();
    }
});



async function addToCart(memeId, button) {
    try {
        const response = await fetch("/api/cart", {
            method: "POST",
            credentials: "include",              // sends your login cookie
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ memeId, quantity: 1 })
        });

        const text = await response.text();
        let data = {};
        try { data = text ? JSON.parse(text) : {}; } catch { console.error("Not JSON:", text); }

        if (response.status === 401) {           // not logged in
            window.location.href = "/login";
            return;
        }
        if (!response.ok) {
            alert(data.message || `Could not add to cart (${response.status})`);
            return;
        }

        button.textContent = "Added!";
        setTimeout(() => (button.textContent = "Add to Cart"), 1500);
    } catch (err) {
        console.error(err);
        alert("Could not reach the server");
    }
}



/*Uploading memes*/
memeImg?.addEventListener("change", uploadImage);

function uploadImage() {
    let imgLink = URL.createObjectURL(memeImg.files[0]);
    imgView.style.backgroundImage = `url(${imgLink})`;
    imgView.textContent = "";
    imgView.style.border = 0;
}

dropArea?.addEventListener("dragover", function(e) {
    e.preventDefault();
});

dropArea?.addEventListener("drop", function(e) {
    e.preventDefault();
    memeImg.files = e.dataTransfer.files;
    uploadImage();
});

async function loadMemeDetail() {
    const detailImg = document.getElementById("meme-detail-img");
    if (!detailImg) return; // Only runs on /meme/ page

    const params = new URLSearchParams(window.location.search);
    const id = params.get("id");
    const titleEl = document.getElementById("meme-detail-title");
    const descEl = document.getElementById("meme-detail-desc");
    const priceEl = document.getElementById("meme-detail-price");
    const detailAddBtn = document.getElementById("addToCart-btn");

    if (!id) {
        if (titleEl) titleEl.textContent = "No meme ID specified";
        return;
    }

    try {
        const response = await fetch("/api/memes");
        if (!response.ok) throw new Error(`HTTP ${response.status}`);

        const data = await response.json();
        const memes = Array.isArray(data.results) ? data.results : [];
        const meme = memes.find((item) => String(item.ID) === String(id));

        if (!meme) {
            if (titleEl) titleEl.textContent = "Meme not found";
            return;
        }

        const formattedPrice = `$${Number(meme.price ?? 0).toFixed(2)}`;
        if (titleEl) titleEl.textContent = meme.title || "Untitled";
        if (descEl) descEl.textContent = meme.description || "";
        if (priceEl) priceEl.textContent = formattedPrice;

        detailImg.src = meme.image ? `/api/meme/${encodeURIComponent(meme.image)}` : "";
        detailImg.alt = meme.title || "Meme image";

        if (detailAddBtn) detailAddBtn.dataset.id = meme.ID ?? meme.id;
    } catch (err) {
        console.error("Failed to load meme detail:", err);
        if (titleEl) titleEl.textContent = "Could not load meme";
    }
}



async function loadCart() {
    const cartItems = document.querySelector(".cart-items");
    if (!cartItems) return;

    try {
        const response = await fetch("/api/cart", { credentials: "include" });
        if (response.status === 401) { window.location.href = "/login"; return; }
        if (!response.ok) throw new Error(response.status);

        const data = await response.json();
        cartItems.innerHTML = "";

        if (!data.results.length) {
            cartItems.textContent = "Your cart is empty.";
            return;
        }

        data.results.forEach((item) => {
            const row = document.createElement("div");
            row.classList.add("cart-row");

            const img = document.createElement("img");
            img.src = `/api/meme/${encodeURIComponent(item.image)}`;
            img.width = 100;
            img.height = 100;

            const title = document.createElement("span");
            title.classList.add("cart-title");
            title.textContent = item.title;

            const price = document.createElement("span");
            price.classList.add("cart-price");
            price.textContent = `$${Number(item.price).toFixed(2)}`;

            const btn = document.createElement("button");
            btn.classList.add("removememe-btn");
            btn.dataset.id = item.meme_id;
            btn.textContent = "Remove";

            row.append(img, title, price, btn);
            cartItems.appendChild(row);
        });
    } catch (err) {
        console.error(err);
        cartItems.textContent = "Could not load cart.";
    }
}



function init() {
    loadMemes();
    loadMemeDetail();
    loadCart();
}

if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", init);
} else {
    init();
}

function requireLogin(req, res, next) {
    if (!req.session?.userId) return res.status(401).json({ message: "Please log in" });
    next();
}

app.post("/api/cart", requireLogin, express.json(), async (req, res) => {
    const memeId = Number(req.body.memeId);
    if (!Number.isInteger(memeId)) return res.status(400).json({ message: "Invalid meme" });

    await db.query(
        `INSERT INTO cart (user_id, meme_id, quantity) VALUES (?, ?, 1)
         ON DUPLICATE KEY UPDATE quantity = quantity + 1`,
        [req.session.userId, memeId]
    );
    res.status(201).json({ message: "Added" });
});

app.get("/api/cart", requireLogin, async (req, res) => {
    const [rows] = await db.query(
        `SELECT c.meme_id, c.quantity, m.title, m.price, m.image
         FROM cart c JOIN memes m ON m.ID = c.meme_id
         WHERE c.user_id = ?`,
        [req.session.userId]
    );
    res.json({ results: rows });
});

app.delete("/api/cart/:memeId", requireLogin, async (req, res) => {
    await db.query("DELETE FROM cart WHERE user_id = ? AND meme_id = ?",
        [req.session.userId, req.params.memeId]);
    res.json({ message: "Removed" });
});



/*Creates front page list of memes*/
async function loadMemes() {
    const listEl = document.getElementById("meme-list") || memeList;
    if(!listEl) return;
    try {
        const response = await fetch("/api/memes");
        if (!response.ok) throw new Error(`${response.status}`);
        
        const data = await response.json();
        const memes = data.results;

        if(!Array.isArray(memes)) {
            throw new Error("not array");
        }

        listEl.innerHTML = "";

        if(memes.length == 0) {
            listEl.textContent = "no memes yet...";
            return;
        }

        memes.forEach((m) => {
            const newMeme = document.createElement("div");
            newMeme.classList.add("meme");
            if(m.ID !== undefined) {
                newMeme.dataset.id = m.ID;
            }

            const title = document.createElement("span");
            title.classList.add("meme-title");
            title.textContent = m.title || "untitled";

            const img = document.createElement("img");
            img.classList.add("meme-img");
            const imgKey = m.image || "";
            img.src = m.image_url || (imgKey ? `/api/meme/${encodeURIComponent(imgKey)}` : "");
            img.alt = m.title || "img here";
            img.loading = "lazy";
            img.addEventListener("click", (e) => {
                e.preventDefault();
                e.stopPropagation();
                const memeId = m.ID ?? m.id;
                if(memeId == undefined || memeId == null) {
                    alert("missing meme id");
                    return;
                }
                window.location.assign(`/meme/?id=${encodeURIComponent(memeId)}`);
            });

            const price = document.createElement("span");
            price.classList.add("meme-price");
            price.textContent = `$${Number(" " + m.price).toFixed(2)}`;

            const memeId = m.ID ?? m.id;

            const btn = document.createElement("button");
            btn.type = "button";
            btn.classList.add("addToCart-btn");
            btn.dataset.id = memeId;
            btn.textContent = "Add to Cart";

            newMeme.append(img, title, price, btn);
            listEl.appendChild(newMeme);
        });

    }catch(err) {
            console.error(err);
            memeList.textContent = "could not load memes";
        }
}

if(document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", loadMemes);
} else {
   loadMemes(); 
   loadMemeDetail();
}



/*Checks when buttons are pushed*/
hometxt?.addEventListener("click", () => {
    console.log("home");
}); 

homebtn?.addEventListener("click", () => {
    console.log("home");
});

signUpbtn?.addEventListener("click", () => {
    console.log("signup");
});

loginbtn?.addEventListener("click", () => {
    console.log("login");
});

cartbtn?.addEventListener("click", () => {
    console.log("cart");
});

uploadpgbtn?.addEventListener("click", () => {
    console.log("upload pg");
});



/*Creates post request for upload form*/
if (uploadForm) {
    uploadForm.addEventListener("submit", async (event) => {
        event.preventDefault();

        const memeImg = document.getElementById("meme-img").files[0];
        const title = document.getElementById("title-input").value.trim();
        const price = document.getElementById("price-input").value;
        const desc = document.getElementById("desc-input").value;
        const errorEl = document.getElementById("err");
        errorEl.textContent = "";

        const formData = new FormData();
        formData.append("file", memeImg);
        formData.append("title", title);
        formData.append("price", price);
        formData.append("desc", desc);

        if (!memeImg) {
            errorEl.textContent = data.message || "Upload image";
            return;
        }

        try {
            const response1 = await fetch("/api/upload/file", {
                method: "POST",
                body: formData
        });

        console.log(response1.status, response1.url);
        const text = await response1.text();
        console.log("raw body:", text);
        
        let data = {};
        try {
            data = text ? JSON.parse(text) : {};
        }
        catch {
            console.error("Not valid JSON:", text);
        }

        if(!response1.ok) {
            errorEl.textContent = data.message || "Upload failed (${response1.status})";
            uploadForm.reset();
            return;
        }
        console.log("uploaded:", data);
        uploadForm.reset();

        console.log("form exists");
        localStorage.setItem("token", data.token);
        window.location.href = "/home";
            
        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            uploadForm.reset();
        }  
    });
}



/*Creates post request for admin login form*/
if (adminLoginForm) {
    adminLoginForm.addEventListener("submit", async (event) => {
        event.preventDefault();

        const username = document.getElementById("username-input").value;
        const password = document.getElementById("password-input").value;
        const errorEl = document.getElementById("err");
        errorEl.textContent = "";

        try {
            const response = await fetch("/api/login/admin", {
                method: "POST",
                headers: {"Content-Type": "application/json"},
                body: JSON.stringify({username, password})
            });

            console.log(response.status, response.url);
            const text = await response.text();
            console.log("raw body:", text);
       
            let data = {};
            try {
                data = text ? JSON.parse(text) : {};
            }
            catch {
                console.error("Not valid JSON:", text);
            }

            console.log("form exists");
            

            if(!response.ok) {
                errorEl.textContent = data.message || "Login failed";
                loginForm.reset();
                return;
            }

            localStorage.setItem("token", data.token);
            adminLoginForm.reset();
            window.location.href = "/admin";
            
        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            adminLoginForm.reset();
        }
    });
}



/*Creates post request for user login form*/
if (loginForm) {
    loginForm.addEventListener("submit", async (event) => {
        event.preventDefault();

        const username = document.getElementById("username-input").value;
        const password = document.getElementById("password-input").value;
        const errorEl = document.getElementById("err");
        errorEl.textContent = "";

        try {
            const response = await fetch("/api/login", {
                method: "POST",
                headers: {"Content-Type": "application/json"},
                body: JSON.stringify({username, password})
            });

            console.log(response.status, response.url);
            const text = await response.text();
            console.log("raw body:", text);
       
            let data = {};
            try {
                data = text ? JSON.parse(text) : {};
            }
            catch {
                console.error("Not valid JSON:", text);
            }

            console.log("form exists");
            

            if(!response.ok) {
                errorEl.textContent = data.message || "Login failed";
                loginForm.reset();
                return;
            }

            localStorage.setItem("token", data.token);
            loginForm.reset();
            window.location.href = "/home";
            
        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            loginForm.reset();
        }
    });
}



/*Creates post request for sign up form*/
if (signupForm) {
    signupForm.addEventListener("submit", async (event) => {  
        event.preventDefault();

        console.log("form exists");

        const firstName = document.getElementById("first-name-input").value.trim();
        const lastName = document.getElementById("last-name-input").value.trim();
        const username = document.getElementById("username-input").value.trim();
        const password = document.getElementById("password-input").value;
        const passwordRe = document.getElementById("password-re-input").value;
        const errorEl = document.getElementById("err");
        errorEl.textContent = "";

        if (password !== passwordRe) {
            errorEl.textContent = "Passwords do not match";
            return;
        }

        try {
            const response = await fetch("/api/signup", {
                method: "POST",
                headers: {"Content-Type": "application/json"},
                body: JSON.stringify({username, password, firstName, lastName})
            });
            
            console.log(response.status, response.url);
            const text = await response.text();
            console.log("raw body:", text);
       
            let data = {};
            try {
                data = text ? JSON.parse(text) : {};
            } catch {
                console.error("Not valid JSON:", text);
            }

            if(!response.ok) {
                errorEl.textContent = data.message || "Sign up failed";
                signupForm.reset();
                return;
            }

            localStorage.setItem("token", data.token);
            signupForm.reset();
            window.location.href = "/";

        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            signupForm.reset();
        }
    });
}
