import { createContext, type ReactNode, useContext, useEffect, useMemo, useState } from 'react'
import { emptyScene, type Pointer, type Scene } from './scene'

interface SceneState {
  scene: Scene
  pointer: Pointer
}

interface SceneActions {
  setScene: (scene: Scene) => void
  setPointer: (pointer: Pointer) => void
}

const StateContext = createContext<SceneState>({ scene: emptyScene, pointer: null })
const ActionsContext = createContext<SceneActions>({ setScene: () => {}, setPointer: () => {} })

export function SceneProvider({ children }: { children: ReactNode }) {
  const [scene, setScene] = useState<Scene>(emptyScene)
  const [pointer, setPointer] = useState<Pointer>(null)
  const state = useMemo(() => ({ scene, pointer }), [scene, pointer])
  const actions = useMemo(() => ({ setScene, setPointer }), [])
  return (
    <ActionsContext value={actions}>
      <StateContext value={state}>{children}</StateContext>
    </ActionsContext>
  )
}

export const useSceneState = () => useContext(StateContext)
export const useRoutePointer = () => useContext(ActionsContext).setPointer

export function useScene(scene: Scene) {
  const { setScene } = useContext(ActionsContext)
  useEffect(() => setScene(scene), [scene, setScene])
}
