import React, { useState, useMemo } from 'react';

// Color mapping for token types
const tokenColors = {
  KEYWORD: { bg: '#e8f5e9', color: '#2e7d32', darkBg: '#1b5e20', darkColor: '#a5d6a7' },
  IDENTIFIER: { bg: '#e3f2fd', color: '#1565c0', darkBg: '#0d47a1', darkColor: '#90caf9' },
  INTEGER_LITERAL: { bg: '#fff3e0', color: '#e65100', darkBg: '#bf360c', darkColor: '#ffcc80' },
  FLOAT_LITERAL: { bg: '#fff8e1', color: '#ff8f00', darkBg: '#ff6f00', darkColor: '#ffe082' },
  STRING_LITERAL: { bg: '#fce4ec', color: '#c2185b', darkBg: '#880e4f', darkColor: '#f48fb1' },
  CHAR_LITERAL: { bg: '#f3e5f5', color: '#7b1fa2', darkBg: '#4a148c', darkColor: '#ce93d8' },
  OPERATOR: { bg: '#efebe9', color: '#4e342e', darkBg: '#3e2723', darkColor: '#bcaaa4' },
  PUNCTUATION: { bg: '#eceff1', color: '#37474f', darkBg: '#263238', darkColor: '#b0bec5' },
  COMMENT: { bg: '#f5f5f5', color: '#757575', darkBg: '#424242', darkColor: '#9e9e9e' },
  PREPROCESSOR: { bg: '#e8eaf6', color: '#3f51b5', darkBg: '#1a237e', darkColor: '#9fa8da' },
  UNKNOWN: { bg: '#ffebee', color: '#c62828', darkBg: '#b71c1c', darkColor: '#ef9a9a' },
  EOF: { bg: '#fafafa', color: '#9e9e9e', darkBg: '#616161', darkColor: '#bdbdbd' },
};

const TokenTable = ({ tokens, onTokenClick, darkMode }) => {
  const [filter, setFilter] = useState('ALL');
  const [searchTerm, setSearchTerm] = useState('');
  const [sortConfig, setSortConfig] = useState({ key: null, direction: 'asc' });

  // Get unique token types for filter dropdown
  const tokenTypes = useMemo(() => {
    const types = new Set(tokens.map(t => t.type));
    return ['ALL', ...Array.from(types).sort()];
  }, [tokens]);

  // Token count summary
  const tokenCounts = useMemo(() => {
    const counts = {};
    tokens.forEach(t => {
      counts[t.type] = (counts[t.type] || 0) + 1;
    });
    return counts;
  }, [tokens]);

  // Filter and search tokens
  const filteredTokens = useMemo(() => {
    let result = tokens;
    
    if (filter !== 'ALL') {
      result = result.filter(t => t.type === filter);
    }
    
    if (searchTerm) {
      const term = searchTerm.toLowerCase();
      result = result.filter(t => 
        (t.lexeme || t.value || '').toLowerCase().includes(term) ||
        t.type.toLowerCase().includes(term)
      );
    }

    // Apply sorting
    if (sortConfig.key) {
      result = [...result].sort((a, b) => {
        let aVal = a[sortConfig.key];
        let bVal = b[sortConfig.key];
        
        if (typeof aVal === 'string') {
          aVal = aVal.toLowerCase();
          bVal = bVal.toLowerCase();
        }
        
        if (aVal < bVal) return sortConfig.direction === 'asc' ? -1 : 1;
        if (aVal > bVal) return sortConfig.direction === 'asc' ? 1 : -1;
        return 0;
      });
    }

    return result;
  }, [tokens, filter, searchTerm, sortConfig]);

  // Handle column sorting
  const handleSort = (key) => {
    setSortConfig(prev => ({
      key,
      direction: prev.key === key && prev.direction === 'asc' ? 'desc' : 'asc'
    }));
  };

  // Export to CSV
  const exportToCSV = () => {
    const headers = ['Type', 'Value', 'Line', 'Column'];
    const rows = filteredTokens.map(t => [
      t.type,
      `"${(t.lexeme || t.value || '').replace(/"/g, '""')}"`,
      t.line,
      t.column
    ]);
    
    const csv = [headers.join(','), ...rows.map(r => r.join(','))].join('\n');
    const blob = new Blob([csv], { type: 'text/csv' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'tokens.csv';
    a.click();
    URL.revokeObjectURL(url);
  };

  const getTokenStyle = (type) => {
    const colors = tokenColors[type] || tokenColors.UNKNOWN;
    return {
      backgroundColor: darkMode ? colors.darkBg : colors.bg,
      color: darkMode ? colors.darkColor : colors.color,
    };
  };

  const getSortIndicator = (key) => {
    if (sortConfig.key !== key) return ' ↕';
    return sortConfig.direction === 'asc' ? ' ↑' : ' ↓';
  };

  return (
    <div className="token-table-container">
      {/* Summary Bar */}
      <div className="token-summary">
        <h3>Token Summary ({tokens.length} total)</h3>
        <div className="summary-chips">
          {Object.entries(tokenCounts).map(([type, count]) => (
            <span
              key={type}
              className="summary-chip"
              style={getTokenStyle(type)}
              onClick={() => setFilter(type)}
              title={`Click to filter by ${type}`}
            >
              {type}: {count}
            </span>
          ))}
        </div>
      </div>

      {/* Controls */}
      <div className="table-controls">
        <div className="control-group">
          <label htmlFor="filter">Filter by type:</label>
          <select
            id="filter"
            value={filter}
            onChange={(e) => setFilter(e.target.value)}
            className="filter-select"
          >
            {tokenTypes.map(type => (
              <option key={type} value={type}>{type}</option>
            ))}
          </select>
        </div>

        <div className="control-group">
          <label htmlFor="search">Search:</label>
          <input
            id="search"
            type="text"
            value={searchTerm}
            onChange={(e) => setSearchTerm(e.target.value)}
            placeholder="Search tokens..."
            className="search-input"
          />
        </div>

        <button onClick={exportToCSV} className="export-btn" title="Export to CSV">
          📥 Export CSV
        </button>
      </div>

      {/* Token Table */}
      <div className="table-wrapper">
        <table className="token-table">
          <thead>
            <tr>
              <th onClick={() => handleSort('type')} className="sortable">
                Type{getSortIndicator('type')}
              </th>
              <th onClick={() => handleSort('lexeme')} className="sortable">
                Value{getSortIndicator('lexeme')}
              </th>
              <th onClick={() => handleSort('line')} className="sortable">
                Line{getSortIndicator('line')}
              </th>
              <th onClick={() => handleSort('column')} className="sortable">
                Column{getSortIndicator('column')}
              </th>
            </tr>
          </thead>
          <tbody>
            {filteredTokens.length === 0 ? (
              <tr>
                <td colSpan="4" className="no-results">
                  No tokens found
                </td>
              </tr>
            ) : (
              filteredTokens.map((token, index) => (
                <tr
                  key={index}
                  onClick={() => onTokenClick(token)}
                  className="token-row"
                  style={getTokenStyle(token.type)}
                  title="Click to highlight in editor"
                >
                  <td className="token-type">
                    <span className="type-badge" style={getTokenStyle(token.type)}>
                      {token.type}
                    </span>
                  </td>
                  <td className="token-value">
                    <code>{token.lexeme || token.value}</code>
                  </td>
                  <td className="token-line">{token.line}</td>
                  <td className="token-column">{token.column}</td>
                </tr>
              ))
            )}
          </tbody>
        </table>
      </div>

      {/* Showing count */}
      <div className="table-footer">
        Showing {filteredTokens.length} of {tokens.length} tokens
      </div>
    </div>
  );
};

export default TokenTable;
