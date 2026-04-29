# C Lexical Analyser

A full-stack web application for tokenizing C source code. Enter C code, click "Analyse", and see tokenized output in a color-coded, interactive table.

## Architecture

```
┌─────────────────────────────────────────────────────────────────────┐
│                         Frontend (React + Vite)                      │
│                            Port: 5173                                │
│  ┌─────────────────┐  ┌──────────────────┐  ┌───────────────────┐  │
│  │   CodeMirror    │  │   Token Table    │  │   App Component   │  │
│  │   C Editor      │  │   with Filter    │  │   State Manager   │  │
│  │   Highlighting  │  │   Search/Export  │  │   Dark/Light Mode │  │
│  └─────────────────┘  └──────────────────┘  └───────────────────┘  │
└────────────────────────────────┬────────────────────────────────────┘
                                 │ POST /api/lex
                                 │ {"code": "..."}
                                 ▼
┌─────────────────────────────────────────────────────────────────────┐
│                     Backend (C + libmicrohttpd)                      │
│                            Port: 8080                                │
│  ┌─────────────────┐  ┌──────────────────┐  ┌───────────────────┐  │
│  │   HTTP Server   │  │   C Lexer        │  │   cJSON           │  │
│  │   CORS Support  │  │   Tokenizer      │  │   JSON Handling   │  │
│  │   POST /api/lex │  │   All C Tokens   │  │   Request/Response│  │
│  └─────────────────┘  └──────────────────┘  └───────────────────┘  │
└─────────────────────────────────────────────────────────────────────┘
```

## Features

- **Full C Lexer**: Recognizes all C99 tokens including:
  - Keywords (auto, break, case, char, const, continue, etc.)
  - Identifiers
  - Integer literals (decimal, hex, octal, binary)
  - Float literals (with exponents)
  - String and character literals (with escape sequences)
  - Operators (arithmetic, logical, bitwise, assignment, compound)
  - Punctuation
  - Comments (single-line and multi-line)
  - Preprocessor directives

- **Interactive UI**:
  - CodeMirror 6 editor with C syntax highlighting
  - Click-to-highlight: Click a token in the table to highlight it in the editor
  - Error line highlighting
  - Token count summary bar
  - Filter tokens by type
  - Search tokens by value
  - Sortable columns
  - CSV export

- **Theme Support**: Dark and light mode with system preference detection

## Token Types

| Token Type | Description | Example |
|------------|-------------|---------|
| KEYWORD | C reserved words | `int`, `return`, `if` |
| IDENTIFIER | Variable/function names | `main`, `count`, `printf` |
| INTEGER_LITERAL | Integer numbers | `42`, `0xFF`, `0b1010` |
| FLOAT_LITERAL | Floating-point numbers | `3.14`, `1.0e-5` |
| STRING_LITERAL | String constants | `"Hello, World!"` |
| CHAR_LITERAL | Character constants | `'A'`, `'\n'` |
| OPERATOR | Operators | `+`, `->`, `&&`, `<<=` |
| PUNCTUATION | Delimiters | `{`, `}`, `;`, `,` |
| COMMENT | Comments | `// comment`, `/* block */` |
| PREPROCESSOR | Preprocessor directives | `#include`, `#define` |
| UNKNOWN | Unrecognized tokens | Invalid characters |
| EOF | End of file marker | - |

## Prerequisites

### Backend
- GCC or compatible C compiler
- libmicrohttpd development library
- Make

#### Installing libmicrohttpd

**Ubuntu/Debian:**
```bash
sudo apt-get install libmicrohttpd-dev
```

**macOS (Homebrew):**
```bash
brew install libmicrohttpd
```

**Windows (MSYS2):**
```bash
pacman -S mingw-w64-x86_64-libmicrohttpd
```

### Frontend
- Node.js 18+ 
- npm or yarn

## Installation

### 1. Clone and Setup

```bash
cd lexer-project
```

### 2. Build Backend

```bash
cd backend
make
```

This compiles:
- `lexer_server` - The HTTP server with embedded lexer
- `test_lexer` - Test program for the lexer

### 3. Install Frontend Dependencies

```bash
cd ../frontend
npm install
```

## Running the Application

### 1. Start the Backend Server

```bash
cd backend
make run
# Or directly: ./lexer_server
```

The server starts on `http://localhost:8080`

### 2. Start the Frontend Development Server

In a new terminal:

```bash
cd frontend
npm run dev
```

The frontend starts on `http://localhost:5173`

### 3. Open the Application

Navigate to `http://localhost:5173` in your browser.

## API Reference

### POST /api/lex

Tokenize C source code.

**Request:**
```json
{
  "code": "int main() { return 0; }"
}
```

**Response:**
```json
{
  "tokens": [
    {"type": "KEYWORD", "value": "int", "line": 1, "column": 1},
    {"type": "IDENTIFIER", "value": "main", "line": 1, "column": 5},
    {"type": "PUNCTUATION", "value": "(", "line": 1, "column": 9},
    {"type": "PUNCTUATION", "value": ")", "line": 1, "column": 10},
    {"type": "PUNCTUATION", "value": "{", "line": 1, "column": 12},
    {"type": "KEYWORD", "value": "return", "line": 1, "column": 14},
    {"type": "INTEGER_LITERAL", "value": "0", "line": 1, "column": 21},
    {"type": "PUNCTUATION", "value": ";", "line": 1, "column": 22},
    {"type": "PUNCTUATION", "value": "}", "line": 1, "column": 24},
    {"type": "EOF", "value": "", "line": 1, "column": 25}
  ],
  "errors": []
}
```

### GET /api/health

Health check endpoint.

**Response:**
```json
{
  "status": "ok"
}
```

## Testing

### Run Lexer Tests

```bash
cd backend
make test
./test_lexer
```

### Run Frontend Tests (if configured)

```bash
cd frontend
npm test
```

## Project Structure

```
lexer-project/
├── backend/
│   ├── lexer.h          # Token definitions and function declarations
│   ├── lexer.c          # Full C lexer implementation
│   ├── cJSON.h          # JSON library header
│   ├── cJSON.c          # JSON library implementation
│   ├── server.c         # HTTP server with libmicrohttpd
│   ├── test_lexer.c     # Lexer test program
│   └── Makefile         # Build configuration
│
├── frontend/
│   ├── index.html       # HTML entry point
│   ├── package.json     # NPM dependencies
│   ├── vite.config.js   # Vite configuration with proxy
│   └── src/
│       ├── main.jsx     # React entry point
│       ├── App.jsx      # Main application component
│       ├── App.css      # Application styles
│       ├── Editor.jsx   # CodeMirror editor component
│       └── TokenTable.jsx # Token display table component
│
└── README.md            # This file
```

## Troubleshooting

### Backend won't compile
- Ensure libmicrohttpd is installed
- Check that GCC is available in your PATH
- On Windows, use MSYS2 or WSL

### Frontend can't connect to backend
- Ensure the backend is running on port 8080
- Check that no firewall is blocking the connection
- Verify the Vite proxy configuration in `vite.config.js`

### LSP errors in editor
- The LSP errors about missing headers (`stdlib.h`, etc.) are editor configuration issues
- The code compiles correctly with GCC which finds system headers

## License

MIT License
