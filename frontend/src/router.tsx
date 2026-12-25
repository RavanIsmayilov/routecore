import { createBrowserRouter, Navigate } from 'react-router'
import { ClosuresPage } from '@/features/closures/ClosuresPage'
import { ComparePage } from '@/features/compare/ComparePage'
import { NetworkPage } from '@/features/network/NetworkPage'
import { PlanPage } from '@/features/plan/PlanPage'
import { AppLayout } from '@/layout/AppLayout'
import { ErrorScreen } from '@/layout/ErrorScreen'

export const router = createBrowserRouter([
  {
    element: <AppLayout />,
    errorElement: <ErrorScreen />,
    children: [
      { index: true, element: <PlanPage /> },
      { path: 'closed-roads', element: <ClosuresPage /> },
      { path: 'algorithms', element: <ComparePage /> },
      { path: 'network', element: <NetworkPage /> },
      { path: '*', element: <Navigate to="/" replace /> },
    ],
  },
])
