# ShopSmart — E-Commerce Product Search and Sorting System

A browser-based e-commerce catalogue and shopping cart with a modular **C99** backend, an **HTML/CSS** frontend, and a lightweight **Node.js** CGI bridge, built to demonstrate searching, sorting, and advanced data structures on a 60-product CSV catalogue.

Project-Based Learning (PBL) project for **Advanced Data Structures (`25CS21001`)**, B.Tech CSE (Cyber Security), Geethanjali College of Engineering and Technology, 2026–2027.

---

## Features

- **Catalogue browsing** of 60 products across 5 categories (Electronics, Fashion, Books, Accessories, Home & Living), with category and price-range filters.
- **Keyword search** over product names and descriptions using the KMP algorithm.
- **Prefix suggestions** for product names using a Trie (`action=suggestions`).
- **Product details** page that looks up a product by ID using Jump Search.
- **Sorting** by price (Merge Sort, low to high or high to low), rating (Quick Sort, highest first), and product ID (Radix Sort, the default order).
- **Top-rated products** on the homepage, picked with a binary max-heap.
- **Shopping cart** stored per session in CSV files, with a session cookie, stock checks, and totals calculated from the server-side catalogue prices.
- **Algorithm Lab** (`action=lab`): an interactive page that runs and inspects every search algorithm and data structure, including Boyer–Moore search, Fibonacci Search, the AVL tree price-range query, and the four hash-table collision strategies.
- **Automated test suite** covering catalogue loading, searching, sorting, data structures, and cart persistence (39 tests).

## Algorithms and Data Structures

| Algorithm / data structure | Where it is used |
|---|---|
| KMP (Knuth–Morris–Pratt) string matching | Keyword search on the search results page |
| Boyer–Moore string matching | Alternative keyword search, demonstrated in the Algorithm Lab |
| Jump Search | Product-ID lookup for the product details page |
| Fibonacci Search | Product-ID lookup, demonstrated in the Algorithm Lab |
| Merge Sort | Sort products by price (ascending and descending) |
| Quick Sort | Sort products by rating (highest first) |
| Radix Sort (LSD, base 10) | Sort products by ID (default catalogue order) |
| AVL tree | Price-ordered index with price-range queries, demonstrated in the Algorithm Lab |
| Binary max-heap | Top-rated products on the homepage |
| Trie (prefix tree) | Prefix suggestions for product names |
| Hash table (linear probing, quadratic probing, double hashing, separate chaining) | ID lookup with four collision-resolution strategies, compared in the Algorithm Lab |
| CSV files | Product catalogue (`data/products.csv`) and per-session carts (`data/carts/<session_id>.csv`) |

## Tech Stack

| Layer | Technology |
|---|---|
| Backend | C (C99), compiled with GCC |
| Frontend | HTML5 and CSS3 (pages are rendered by the C backend) |
| Server | `server.js`, a small Node.js HTTP server that serves static files and runs the C program as a CGI executable |
| Storage | CSV files (no database) |
| Build | `Makefile` (Linux/macOS), `build.bat` (Windows) |

## Project Structure

```
ShopSmart/
├── assets/
│   └── images/
│       ├── .gitkeep
│       └── placeholder.svg        # Shown when a product image is missing
├── backend/
│   ├── main.c                     # CGI entry point and request router
│   ├── products.c / products.h    # Product struct, CSV loading, product cards
│   ├── searching.c / searching.h  # KMP, Boyer–Moore, Jump Search, Fibonacci Search
│   ├── sorting.c / sorting.h      # Merge Sort, Quick Sort, Radix Sort
│   ├── avl.c / avl.h              # AVL tree for price-range queries
│   ├── heap.c / heap.h            # Binary max-heap for top-rated products
│   ├── trie.c / trie.h            # Trie for prefix suggestions
│   ├── hashing.c / hashing.h      # Hash table with four collision strategies
│   ├── cart.c / cart.h            # Session cart stored in CSV files
│   └── cgi.c / cgi.h              # Request parsing, URL decoding, session cookies, HTML layout
├── data/
│   ├── products.csv               # 60-product catalogue
│   └── carts/
│       └── .gitkeep               # Session cart files are created here at runtime
├── frontend/
│   ├── index.html                 # Static landing page
│   ├── products.html              # Redirects to the catalogue page
│   ├── product-details.html       # Redirects to the product details page
│   ├── cart.html                  # Redirects to the cart page
│   └── css/
│       └── style.css              # Stylesheet
├── tests/
│   └── test_suite.c               # Automated test suite
├── .gitignore
├── build.bat                      # Windows build script
├── Makefile                       # Linux/macOS build
├── README.md
└── server.js                      # Node.js CGI bridge (port 8080 by default)
```

The `cgi-bin/` folder is created by the build and holds the compiled `shop.cgi` (and `shop.exe` on Windows).

## Getting Started

### Prerequisites

- A C compiler that supports C99 (GCC or Clang)
- Node.js (to run `server.js`)
- `make` on Linux/macOS

### Linux / macOS

```bash
git clone https://github.com/reshman-cllg/ShopSmart.git
cd ShopSmart
make
node server.js
```

### Windows

Install GCC (for example through MSYS2; `build.bat` also looks in `C:\msys64\ucrt64\bin`) and Node.js, then run in Command Prompt:

```cmd
git clone https://github.com/reshman-cllg/ShopSmart.git
cd ShopSmart
build.bat
node server.js
```

### Open the app

Open [http://localhost:8080/](http://localhost:8080/) in a browser. The root URL redirects to the store home page at `/cgi-bin/shop.cgi?action=home`. To use a different port, set the `PORT` environment variable before starting the server.

Useful pages:

| Page | URL |
|---|---|
| Home | `/cgi-bin/shop.cgi?action=home` |
| Catalogue | `/cgi-bin/shop.cgi?action=products` |
| Search | `/cgi-bin/shop.cgi?action=search&q=wireless` |
| Prefix suggestions | `/cgi-bin/shop.cgi?action=suggestions&q=lap` |
| Product details | `/cgi-bin/shop.cgi?action=details&id=1` |
| Cart | `/cgi-bin/shop.cgi?action=cart` |
| Algorithm Lab | `/cgi-bin/shop.cgi?action=lab` |

## Running the Tests

Linux / macOS:

```bash
make test
```

Windows (after `build.bat`):

```cmd
tests\test_suite.exe
```

The suite checks catalogue loading, the searching algorithms, the sorting algorithms, the data structures, and cart operations and file persistence, and prints a pass count out of 39.

To remove compiled files: `make clean` on Linux/macOS.

## Product Images

The product images (`assets/images/product_1.jpg` to `product_60.jpg`) are not included in this repository. Product cards rendered by the backend fall back to `assets/images/placeholder.svg` when an image is missing. To show real photos, add the files to `assets/images/` using the names listed in the `image` column of `data/products.csv`.

## Catalogue Format

```csv
id,name,category,price,rating,stock,description,image
1,Wireless Noise Cancelling Headphones,Electronics,199.99,4.8,35,Premium over-ear headphones with active noise cancellation and 30-hour battery life,../assets/images/product_1.jpg
```

## Team

| Name | Roll Number |
|---|---|
| Prathipati Hema Sri Revanth | 25R11A62C5 |
| Sirikonda Mohit | 25R11A6267 |
| Kancharla Reshman | 25R11A62A2 |

**Guide:** Dr. A. Shraban Kumar, Assistant Professor

**Course:** Advanced Data Structures (`25CS21001`), Project-Based Learning
**Programme:** B.Tech CSE (Cyber Security)
**Institution:** Geethanjali College of Engineering and Technology, 2026–2027
