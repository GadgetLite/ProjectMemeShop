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

function removeMeme(button) {
    button.closest(".cart-row, .meme")?.remove();
}

function addtoCartClick(button) {
    const meme = button.closest(".meme");
    if(!meme) return;
    var title = meme.getElementByClassName('meme-title')[0].innerText;
    var price = meme.getElementByClassName('meme-price')[0].innerText;
    var img = meme.getElementByClassName('meme-img')[0].src;   
    addtoCart(title, price, img);
}

function addtoCart(title, price, img) {
    var cartRow = document.createElement('div');
    cartRow.classList.add('cart-row');
    var cartItems = document.getElementsByClassName('cart-items')[0];
    var cartRowContents = `
    <div class="cart-item cart-column">
        <img class="cart-img"> src="${img}
        "width="100" height="100" 
        <span class="cart-title">${title}</span> 
    </div>
    <span class="cart-price cart-column">${price}</span>
    <div class="cart-quantity cart-column">
        <button class=removememe-btn">Remove</button>
    </div>`;
    cartRow.innerHTML = cartRowContents;
    cartItems.append(cartRow);
    cartRow.getElementsByClassName('removememe-btn')[0].addEventListener('click', removeMeme);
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

        detailAddBtn?.addEventListener("click", () => {
            addtoCart(meme.title || "Untitled", formattedPrice, detailImg.src);
        });
    } catch (err) {
        console.error("Failed to load meme detail:", err);
        if (titleEl) titleEl.textContent = "Could not load meme";
    }
}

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

            const title = document.createElement("span");
            title.classList.add("meme-title");
            title.textContent = m.title || "untitled";

            const price = document.createElement("span");
            price.classList.add("meme-price");
            price.textContent = `$${Number(m.price).toFixed(2)}`;

            const btn = document.createElement("button");
            btn.type = "button";
            btn.classList.add("addCart-btn")
            btn.textContent = "Add to Cart";
            btn.addEventListener("click", (e) => {
                e.preventDefault();
                e.stopPropagation();
                const memeId = m.ID ?? m.id;
                if(memeId == undefined || memeId == null) {
                    alert("missing meme id");
                    return;
                }
                window.location.assign(`/meme/?id=${encodeURIComponent(memeId)}`);
            });
            
            newMeme.append(img, title, price);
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
        const imgName = memeImg.name;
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

        /*if (desc.value > ) {
            errorEl.textContent = "Upload and image";
        }


        try {
            const response2 = await fetch("/api/upload/meme", {
                method: "POST",
                headers: {"Content-Type": "application/json"},
                body: JSON.stringify({title, desc, price, imgName})
        });*/

        /*console.log(response2.status, response2.url);
        const text = await response2.text();
        console.log("raw body:", text);

       

        if(!response2.ok) {
            errorEl.textContent = data.message || "Upload failed";
            return;
        }

        localStorage.setItem("text", title);
        const id = new URLSearchParams(window.location.search).get("id");
        if (id) {
            const res = await fetch('/api/meme/${id}');
            const meme = await res.json();
            document.getElementById("meme-img") = meme.image_url;
        }*/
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
