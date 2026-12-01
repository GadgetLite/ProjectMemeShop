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
const headBar = document.querySelector(".bar");
/*-------------------------*/

/* Logs user out*/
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
/*-------------------------*/


/* checks when cart buttons are pressed */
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

        if (res.ok) {
            removeBtn.closest(".cart-row")?.remove();
            loadCart();
        }
    }
});
/*-------------------------*/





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



/* Shows full meme Detail on meme page */
async function loadMemeDetail() {
    const detailImg = document.getElementById("meme-detail-img");
    if (!detailImg) return; /* only runs on meme pg */

    const params = new URLSearchParams(window.location.search);
    const id = params.get("id");
    const titleEl = document.getElementById("meme-detail-title");
    const descEl = document.getElementById("meme-detail-desc");
    const priceEl = document.getElementById("meme-detail-price");
    const detailAddBtn = document.getElementById("addToCart-btn");

    if (!id) { /* DNE */
        if (titleEl) titleEl.textContent = "No meme ID specified";
        return;
    }

    try {
        const response = await fetch("/api/memes");
        if (!response.ok) throw new Error(`HTTP ${response.status}`);

        const data = await response.json();
        const memes = Array.isArray(data.results) ? data.results : []; 
        const meme = memes.find((item) => String(item.ID) === String(id)); /* Gets memes info from array*/

        if (!meme) {
            if (titleEl) titleEl.textContent = "Meme not found";
            return;
        }

        const formattedPrice = `$${Number(meme.price ?? 0).toFixed(2)}`;
        if (titleEl) titleEl.textContent = meme.title || "Untitled"; /* Meme title */
        if (descEl) descEl.textContent = meme.description || ""; /* Meme description */
        if (priceEl) priceEl.textContent = formattedPrice; /* Meme price */

        detailImg.alt = meme.title || "Meme image";
        detailImg.src = meme.image ? `/api/meme/${encodeURIComponent(meme.image)}` : ""; /* Meme img */

        const memeId = meme.ID ?? meme.id;

        const actions = document.getElementById("meme-detail-actions"); /* Add to cart button */
        if (actions && !detailAddBtn) {
            const btn = document.createElement("button");
            btn.type = "button";
            btn.classList.add("addToCart-btn");
            btn.dataset.id = memeId;
            btn.textContent = "Add to Cart";
            actions.appendChild(btn);
        }

        if (detailAddBtn) detailAddBtn.dataset.id = meme.ID ?? meme.id;
    } catch (err) {
        console.error("Failed to load meme detail:", err);
        if (titleEl) titleEl.textContent = "Could not load meme";
    }
}


/* Cart functionality */

/* Adds meme to cart */
async function addToCart(memeId, button) {
    try {
        const response = await fetch("/api/addtocart", { /* Post request */
            method: "POST",
            credentials: "include",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ memeId})
        });

        const text = await response.text();
        let data = {};
        try { 
            data = text ? JSON.parse(text) : {}; 
        } 
        
        catch { 
            console.error("Not JSON:", text); 
        }

        if (response.status === 401) {
            window.location.href = "/";
            return;
        }
        if (!response.ok) {
            alert(data.message || `Could not add to cart (${response.status})`);
            return;
        }

        button.textContent = "Added!"; /* Updates add to cart button */
        setTimeout(() => (button.textContent = "Add to Cart"), 1500);
    } catch (err) {
        console.error(err);
        alert("Could not reach the server");
    }
}
/*-------------------------*/

/* displays memes in cart on cart pg */
async function loadCart() {
    const cartItems = document.querySelector(".cart-items");
    if (!cartItems) return;

    try { /* fetches shopping cart data */
        const response = await fetch("/api/cart", { credentials: "include" });
        if (response.status === 401) { 
            window.location.href = "/login"; 
            return; 
        }

        if (!response.ok) throw new Error(response.status);

        const data = await response.json();
        cartItems.innerHTML = "";

        if (!data.results.length) {
            cartItems.textContent = "Your cart is empty.";
            return;
        }

        let total = 0; /* Total cost of items */

        data.results.forEach((item) => { /* creates display */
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

            const qty = document.createElement("span");
            qty.classList.add("cart-qty");
            qty.textContent = `x${item.quantity}`;

            const btn = document.createElement("button");
            btn.classList.add("removememe-btn");
            btn.dataset.id = item.meme_id;
            btn.textContent = "Remove";

            row.append(img, title, price, qty, btn);
            cartItems.appendChild(row);

            total += Number(item.price) * Number(item.quantity);
        });

        const totalEl = document.getElementById("cart-total");
        if (totalEl) totalEl.textContent = `$${total.toFixed(2)}`;

    } catch (err) {
        console.error(err);
        cartItems.textContent = "Could not load cart.";
    }
}
/*-------------------------*/
/*-------------------------*/


/* Loads data on pages */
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
/*-------------------------*/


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

        memes.forEach((m) => { /* Creates display for meme grid */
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
            price.textContent = `$${Number(m.price).toFixed(2)}`;

            newMeme.addEventListener("click", (e) => {
                e.preventDefault();
                e.stopPropagation();
                const memeId = m.ID ?? m.id;
                if(memeId == undefined || memeId == null) {
                    alert("missing meme id");
                    return;
                }
                window.location.assign(`/meme/?id=${encodeURIComponent(memeId)}`);
            });

            newMeme.append(title, img, price); /* Creates new meme */
            listEl.appendChild(newMeme);
        });

    }catch(err) {
            console.error(err);
            listEl.textContent = "could not load memes";
        }
}



/*Creates post request for upload form*/
if (uploadForm) {
    uploadForm.addEventListener("submit", async (event) => {
        event.preventDefault();

        const file = document.getElementById("meme-img").files[0];
        const title = document.getElementById("title-input").value.trim();
        const price = document.getElementById("price-input").value;
        const desc = document.getElementById("desc-input").value;
        const errorEl = document.getElementById("err");
        errorEl.textContent = "";

        if (!file) {
            errorEl.textContent = "Upload an image";
            return;
        }

        const formData = new FormData(); /* Makes it so that the img can be fetched with other data */
        formData.append("file", file);
        formData.append("title", title);
        formData.append("price", price);
        formData.append("desc", desc);

        try {
            const response1 = await fetch("/api/upload/file", { /* Post request */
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
            errorEl.textContent = data.message || `Upload failed (${response1.status})`;
            uploadForm.reset();
            return;
        }

        console.log("uploaded:", data);
        uploadForm.reset();

        console.log("form exists");
        window.location.href = "/home"; /* Redirects to home pg */
            
        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            uploadForm.reset();
        }  
    });
}
/*-------------------------*/


/*Creates post request for admin login form*/
if (adminLoginForm) {
    adminLoginForm.addEventListener("submit", async (event) => {
        event.preventDefault();

        const username = document.getElementById("username-input").value;
        const password = document.getElementById("password-input").value;
        const errorEl = document.getElementById("err");
        errorEl.textContent = "";

        try {
            const response = await fetch("/api/login/admin", { /* Post request */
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
                adminLoginForm.reset();
                return;
            }

            adminLoginForm.reset();
            window.location.href = "/admin"; /* takes you to admin home page after loggin in */
            
        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            adminLoginForm.reset();
        }
    });
}
/*-------------------------*/


/*Creates post request for user login form*/
if (loginForm) {
    loginForm.addEventListener("submit", async (event) => {
        event.preventDefault();

        const username = document.getElementById("username-input").value;
        const password = document.getElementById("password-input").value;
        const errorEl = document.getElementById("err");
        errorEl.textContent = "";

        try {
            const response = await fetch("/api/login", { /* post request */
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

            loginForm.reset();
            window.location.href = "/home"; /* Redirects to home pg after logging in */
            
        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            loginForm.reset();
        }
    });
}
/*-------------------------*/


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
            const response = await fetch("/api/signup", { /* Post request */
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


            signupForm.reset();
            window.location.href = "/"; /* Redirects to login pg after signing up */

        } catch (err) {
            errorEl.textContent = "Could not reach the server";
            console.error(err);
            signupForm.reset();
        }
    });
}
/*-------------------------*/
