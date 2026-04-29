import React, { useState, useCallback, useEffect } from 'react';
import Editor from './Editor';
import TokenTable from './TokenTable';
import './App.css';

// Sample C code for demonstration
const sampleCode = `#include <stdio.h>
#include <stdlib.h>

// Calculate factorial recursively
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

/* Main function
   Entry point of the program */
int main(void) {
    int num = 5;
    float result = 3.14159;
    char *message = "Hello, World!";
    char ch = 'A';
    
    printf("Factorial of %d is %d\\n", num, factorial(num));
    printf("Pi value: %f\\n", result);
    
    for (int i = 0; i < 10; i++) {
        if (i % 2 == 0) {
            printf("%d is even\\n", i);
        }
    }
    
    return 0;
}
`;

function App() {
  const [code, setCode] = useState(sampleCode);
  const [tokens, setTokens] = useState([]);
  const [errors, setErrors] = useState([]);
  const [loading, setLoading] = useState(false);
  const [darkMode, setDarkMode] = useState(() => {
    // Check for saved preference or system preference
    const saved = localStorage.getItem('darkMode');
    if (saved !== null) return JSON.parse(saved);
    return window.matchMedia('(prefers-color-scheme: dark)').matches;
  });
  const [highlightedToken, setHighlightedToken] = useState(null);
  const [errorLines, setErrorLines] = useState([]);

  // Save dark mode preference
  useEffect(() => {
    localStorage.setItem('darkMode', JSON.stringify(darkMode));
    document.body.classList.toggle('dark-mode', darkMode);
  }, [darkMode]);

  // Update error lines when errors change
  useEffect(() => {
    const lines = errors.map(err => err.line).filter(Boolean);
    setErrorLines(lines);
  }, [errors]);

  // Analyse the code
  const handleAnalyse = useCallback(async () => {
    if (!code.trim()) {
      setErrors([{ message: 'Please enter some C code to analyse' }]);
      return;
    }

    setLoading(true);
    setErrors([]);
    setTokens([]);
    setHighlightedToken(null);

    try {
      const response = await fetch('/api/lex', {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify({ code }),
      });

      if (!response.ok) {
        throw new Error(`HTTP error! status: ${response.status}`);
      }

      const data = await response.json();
      
      if (data.tokens) {
        setTokens(data.tokens);
      }
      
      if (data.errors && data.errors.length > 0) {
        setErrors(data.errors);
      }
    } catch (err) {
      console.error('Analysis error:', err);
      setErrors([{ 
        message: `Failed to analyse code: ${err.message}. Make sure the backend server is running on port 8080.` 
      }]);
    } finally {
      setLoading(false);
    }
  }, [code]);

  // Handle token click - highlight in editor
  const handleTokenClick = useCallback((token) => {
    setHighlightedToken(token);
  }, []);

  // Toggle dark mode
  const toggleDarkMode = () => {
    setDarkMode(prev => !prev);
  };

  // Clear all
  const handleClear = () => {
    setCode('');
    setTokens([]);
    setErrors([]);
    setHighlightedToken(null);
  };

  // Load sample code
  const handleLoadSample = () => {
    setCode(sampleCode);
    setTokens([]);
    setErrors([]);
    setHighlightedToken(null);
  };

  return (
    <div className={`app ${darkMode ? 'dark' : 'light'}`}>
      {/* Header */}
      <header className="app-header">
        <div className="header-left">
          <h1>C Lexical Analyser</h1>
          <span className="subtitle">Tokenize C source code</span>
        </div>
        <div className="header-right">
          <button 
            onClick={toggleDarkMode} 
            className="theme-toggle"
            title={darkMode ? 'Switch to light mode' : 'Switch to dark mode'}
          >
            {darkMode ? '☀️' : '🌙'}
          </button>
        </div>
      </header>

      {/* Main Content */}
      <main className="app-main">
        {/* Editor Section */}
        <section className="editor-section">
          <div className="section-header">
            <h2>C Source Code</h2>
            <div className="editor-actions">
              <button onClick={handleLoadSample} className="btn btn-secondary">
                Load Sample
              </button>
              <button onClick={handleClear} className="btn btn-secondary">
                Clear
              </button>
              <button 
                onClick={handleAnalyse} 
                className="btn btn-primary"
                disabled={loading}
              >
                {loading ? 'Analysing...' : 'Analyse'}
              </button>
            </div>
          </div>
          
          <div className="editor-container">
            <Editor
              code={code}
              onChange={setCode}
              darkMode={darkMode}
              highlightedToken={highlightedToken}
              errorLines={errorLines}
            />
          </div>
        </section>

        {/* Results Section */}
        <section className="results-section">
          {/* Error Display */}
          {errors.length > 0 && (
            <div className="error-panel">
              <h3>Errors</h3>
              <ul className="error-list">
                {errors.map((err, index) => (
                  <li key={index} className="error-item">
                    {err.line && <span className="error-location">Line {err.line}: </span>}
                    {err.message}
                  </li>
                ))}
              </ul>
            </div>
          )}

          {/* Token Table */}
          {tokens.length > 0 && (
            <div className="token-panel">
              <h2>Tokens</h2>
              <TokenTable
                tokens={tokens}
                onTokenClick={handleTokenClick}
                darkMode={darkMode}
              />
            </div>
          )}

          {/* Empty State */}
          {tokens.length === 0 && errors.length === 0 && !loading && (
            <div className="empty-state">
              <div className="empty-icon">📝</div>
              <h3>No tokens yet</h3>
              <p>Enter some C code in the editor and click "Analyse" to see the tokens.</p>
            </div>
          )}

          {/* Loading State */}
          {loading && (
            <div className="loading-state">
              <div className="spinner"></div>
              <p>Analysing code...</p>
            </div>
          )}
        </section>
      </main>

      {/* Footer */}
      <footer className="app-footer">
        <p>C Lexical Analyser - Built with React, CodeMirror, and libmicrohttpd</p>
      </footer>
    </div>
  );
}

export default App;
