import { useCallback, useEffect, useRef } from 'react';
import CodeMirror from '@uiw/react-codemirror';
import { cpp } from '@codemirror/lang-cpp';
import { oneDark } from '@codemirror/theme-one-dark';
import { EditorView, Decoration, ViewPlugin } from '@codemirror/view';
import { StateField, StateEffect } from '@codemirror/state';

// Default C code placeholder
const DEFAULT_CODE = `#include <stdio.h>

// A simple Hello World program
int main() {
    printf("Hello, World!\\n");
    return 0;
}
`;

// State effect to set highlighted ranges
const setHighlightEffect = StateEffect.define();
const clearHighlightEffect = StateEffect.define();

// State field to track highlighted ranges
const highlightField = StateField.define({
  create() {
    return Decoration.none;
  },
  update(highlights, tr) {
    for (let e of tr.effects) {
      if (e.is(clearHighlightEffect)) {
        return Decoration.none;
      }
      if (e.is(setHighlightEffect)) {
        const { from, to } = e.value;
        const mark = Decoration.mark({
          class: 'cm-highlighted-token'
        });
        return Decoration.set([mark.range(from, to)]);
      }
    }
    return highlights.map(tr.changes);
  },
  provide: f => EditorView.decorations.from(f)
});

// State effect for error lines
const setErrorLinesEffect = StateEffect.define();
const clearErrorLinesEffect = StateEffect.define();

// State field for error line decorations
const errorLineField = StateField.define({
  create() {
    return Decoration.none;
  },
  update(decorations, tr) {
    for (let e of tr.effects) {
      if (e.is(clearErrorLinesEffect)) {
        return Decoration.none;
      }
      if (e.is(setErrorLinesEffect)) {
        const lines = e.value;
        const decos = [];
        for (const lineNum of lines) {
          const line = tr.state.doc.line(lineNum);
          decos.push(
            Decoration.line({
              class: 'cm-error-line'
            }).range(line.from)
          );
        }
        return Decoration.set(decos, true);
      }
    }
    return decorations.map(tr.changes);
  },
  provide: f => EditorView.decorations.from(f)
});

// Custom theme extension for highlights and errors
const highlightTheme = EditorView.baseTheme({
  '.cm-highlighted-token': {
    backgroundColor: 'rgba(255, 255, 0, 0.4)',
    borderRadius: '2px'
  },
  '.cm-error-line': {
    backgroundColor: 'rgba(255, 0, 0, 0.15)',
    borderLeft: '3px solid #ff4444'
  }
});

export default function Editor({ 
  code, 
  onChange, 
  darkMode, 
  highlightedToken, 
  errorLines,
  editorRef 
}) {
  const viewRef = useRef(null);

  // Handle code changes
  const handleChange = useCallback((value) => {
    onChange(value);
  }, [onChange]);

  // Update highlight when highlightedToken changes
  useEffect(() => {
    if (viewRef.current) {
      const view = viewRef.current;
      if (highlightedToken) {
        const { line, column, lexeme, value } = highlightedToken;
        const tokenValue = lexeme || value || '';
        const length = tokenValue.length;
        try {
          const lineInfo = view.state.doc.line(line);
          const from = lineInfo.from + column - 1;
          const to = from + length;
          view.dispatch({
            effects: setHighlightEffect.of({ from, to }),
            scrollIntoView: true
          });
        } catch (e) {
          console.warn('Could not highlight token:', e);
        }
      } else {
        view.dispatch({
          effects: clearHighlightEffect.of()
        });
      }
    }
  }, [highlightedToken]);

  // Update error lines when they change
  useEffect(() => {
    if (viewRef.current) {
      const view = viewRef.current;
      if (errorLines && errorLines.length > 0) {
        view.dispatch({
          effects: setErrorLinesEffect.of(errorLines)
        });
      } else {
        view.dispatch({
          effects: clearErrorLinesEffect.of()
        });
      }
    }
  }, [errorLines]);

  // Store view reference
  const handleCreateEditor = useCallback((view) => {
    viewRef.current = view;
    if (editorRef) {
      editorRef.current = view;
    }
  }, [editorRef]);

  // Extensions for the editor
  const extensions = [
    cpp(),
    highlightField,
    errorLineField,
    highlightTheme,
    EditorView.updateListener.of((update) => {
      if (update.view && !viewRef.current) {
        handleCreateEditor(update.view);
      }
    })
  ];

  return (
    <CodeMirror
      value={code || DEFAULT_CODE}
      height="100%"
      theme={darkMode ? oneDark : 'light'}
      extensions={extensions}
      onChange={handleChange}
      onCreateEditor={handleCreateEditor}
      placeholder="Enter your C code here..."
      basicSetup={{
        lineNumbers: true,
        highlightActiveLineGutter: true,
        highlightSpecialChars: true,
        history: true,
        foldGutter: true,
        drawSelection: true,
        dropCursor: true,
        allowMultipleSelections: true,
        indentOnInput: true,
        syntaxHighlighting: true,
        bracketMatching: true,
        closeBrackets: true,
        autocompletion: true,
        rectangularSelection: true,
        crosshairCursor: true,
        highlightActiveLine: true,
        highlightSelectionMatches: true,
        closeBracketsKeymap: true,
        defaultKeymap: true,
        searchKeymap: true,
        historyKeymap: true,
        foldKeymap: true,
        completionKeymap: true,
        lintKeymap: true
      }}
    />
  );
}

export { DEFAULT_CODE };
